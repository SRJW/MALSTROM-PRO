#include "UI/CustomComponents/CustomDisplay.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace graintable::ui
{

CustomDisplay::CustomDisplay(Style style,
                             juce::AudioProcessorValueTreeState& apvts,
                             const char* paramId,
                             const juce::String& labelText,
                             int minVal,
                             int maxVal,
                             const juce::String& tooltipText)
    : style_(style),
      apvts_(&apvts),
      paramId_(paramId),
      labelText_(labelText),
      minVal_(minVal),
      maxVal_(maxVal)
{
    apvts_->addParameterListener(paramId_, this);
    setTooltip(tooltipText);

    upBtn_.setOnClick([this]() { stepNumericOrEnum(style_ == Style::NumericSpinner ? +1 : -1); });
    downBtn_.setOnClick([this]() { stepNumericOrEnum(style_ == Style::NumericSpinner ? -1 : +1); });
    addAndMakeVisible(upBtn_);
    addAndMakeVisible(downBtn_);
}

CustomDisplay::CustomDisplay(juce::AudioProcessorValueTreeState& apvts,
                             const dsp::GraintableLibrary& library,
                             const char* tableParamId,
                             const char* indexParamId)
    : style_(Style::OscWaveLCD),
      apvts_(&apvts),
      library_(&library),
      paramId_(tableParamId),
      secondaryParamId_(indexParamId)
{
    apvts_->addParameterListener(paramId_, this);
    apvts_->addParameterListener(secondaryParamId_, this);
    setTooltip("Click to choose Graintable by timbre category (48 tables)");

    upBtn_.setOnClick([this]() { stepNumericOrEnum(-1); });
    downBtn_.setOnClick([this]() { stepNumericOrEnum(+1); });
    addAndMakeVisible(upBtn_);
    addAndMakeVisible(downBtn_);
}

CustomDisplay::CustomDisplay(GraintableSynthProcessor& processor)
    : style_(Style::PresetLCD),
      processor_(&processor)
{
    setTooltip("Click to browse Factory & User Presets by category");
}

CustomDisplay::~CustomDisplay()
{
    if (apvts_ != nullptr && paramId_.isNotEmpty())
        apvts_->removeParameterListener(paramId_, this);
    if (apvts_ != nullptr && secondaryParamId_.isNotEmpty())
        apvts_->removeParameterListener(secondaryParamId_, this);
}

void CustomDisplay::setLiveGrainPosition(float pos) noexcept
{
    if (std::abs(pos - liveGrainPos_) > 0.05f)
    {
        liveGrainPos_ = pos;
        repaint();
    }
}

void CustomDisplay::refreshPreset()
{
    repaint();
}

void CustomDisplay::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<CustomDisplay>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void CustomDisplay::stepNumericOrEnum(int delta)
{
    if (apvts_ == nullptr)
        return;

    if (auto* param = apvts_->getParameter(paramId_))
    {
        const int cur = static_cast<int>(std::lround(param->convertFrom0to1(param->getValue())));
        int next = cur + delta;
        if (style_ == Style::NumericSpinner)
        {
            next = std::clamp(next, minVal_, maxVal_);
        }
        else if (style_ == Style::OscWaveLCD && library_ != nullptr && library_->size() > 0)
        {
            const int cnt = static_cast<int>(library_->size());
            next = (cur + delta + cnt) % cnt;
        }
        else if (style_ == Style::ModCurveCRT)
        {
            constexpr int cnt = static_cast<int>(dsp::ModCurve::NumCurves);
            next = (cur + delta + cnt) % cnt;
        }
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
    }
}

void CustomDisplay::showMenu()
{
    if (style_ == Style::PresetLCD && processor_ != nullptr)
    {
        auto& pm = processor_->getPresetManager();
        pm.rescanUserPresets();
        juce::PopupMenu root;
        std::map<juce::String, juce::PopupMenu> cats;
        for (int i = 0; i < pm.getNumPresets(); ++i)
        {
            const auto& p = pm.getPreset(i);
            cats[p.category].addItem(i + 1, p.name, true, i == pm.getCurrentPresetIndex());
        }
        for (const auto& [c, sub] : cats)
            root.addSubMenu(c, sub);

        root.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [safeThis = juce::Component::SafePointer<CustomDisplay>(this)](int res)
        {
            if (safeThis != nullptr && safeThis->processor_ != nullptr && res > 0)
            {
                safeThis->processor_->getPresetManager().loadPreset(res - 1);
                safeThis->repaint();
            }
        });
        return;
    }

    if (style_ == Style::OscWaveLCD && apvts_ != nullptr && library_ != nullptr)
    {
        juce::PopupMenu root;
        std::map<juce::String, juce::PopupMenu> cats;
        int curIdx = 0;
        if (const auto* raw = apvts_->getRawParameterValue(paramId_))
            curIdx = static_cast<int>(std::lround(raw->load()));

        for (std::size_t i = 0; i < library_->size(); ++i)
        {
            const auto& t = library_->getTable(i);
            cats[dsp::categoryToString(t.category)].addItem(static_cast<int>(i) + 1, t.name, true, static_cast<int>(i) == curIdx);
        }
        for (const auto& [c, sub] : cats)
            root.addSubMenu(c, sub);

        root.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [safeThis = juce::Component::SafePointer<CustomDisplay>(this)](int res)
        {
            if (safeThis != nullptr && safeThis->apvts_ != nullptr && res > 0)
            {
                if (auto* p = safeThis->apvts_->getParameter(safeThis->paramId_))
                    p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(res - 1)));
            }
        });
        return;
    }

    if (style_ == Style::ModCurveCRT && apvts_ != nullptr)
    {
        juce::PopupMenu menu;
        int cur = 0;
        if (const auto* raw = apvts_->getRawParameterValue(paramId_))
            cur = static_cast<int>(std::lround(raw->load()));
        for (int i = 0; i < static_cast<int>(dsp::ModCurve::NumCurves); ++i)
            menu.addItem(i + 1, dsp::Modulator::getCurveName(static_cast<dsp::ModCurve>(i)), true, i == cur);

        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                           [safeThis = juce::Component::SafePointer<CustomDisplay>(this)](int res)
        {
            if (safeThis != nullptr && safeThis->apvts_ != nullptr && res > 0)
            {
                if (auto* p = safeThis->apvts_->getParameter(safeThis->paramId_))
                    p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(res - 1)));
            }
        });
    }
}

void CustomDisplay::mouseUp(const juce::MouseEvent& e)
{
    if (!e.mouseWasClicked())
        return;

    if (style_ == Style::PresetLCD)
        showMenu();
    else if ((style_ == Style::OscWaveLCD || style_ == Style::ModCurveCRT) && e.x < getWidth() - 22)
        showMenu();
}

void CustomDisplay::resized()
{
    if (style_ == Style::PresetLCD)
        return;

    auto area = getLocalBounds();
    if (style_ == Style::NumericSpinner)
        area.removeFromBottom(12);

    auto spinCol = area.removeFromRight(20).reduced(1, style_ == Style::ModCurveCRT ? 7 : 1);
    const int halfH = spinCol.getHeight() / 2;
    upBtn_.setBounds(spinCol.removeFromTop(halfH).reduced(0, 1));
    downBtn_.setBounds(spinCol.reduced(0, 1));
}

void CustomDisplay::paint(juce::Graphics& g)
{
    if (style_ == Style::PresetLCD)
    {
        const auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(Palette::lcdBg);
        g.fillRoundedRectangle(r, 2.0f);
        g.setColour(Palette::lcdGrid.withAlpha(0.5f));
        for (float sx = r.getX() + 3.0f; sx < r.getRight() - 2.0f; sx += 4.0f)
            g.drawVerticalLine(static_cast<int>(sx), r.getY() + 2.0f, r.getBottom() - 2.0f);
        drawBevelGroove(g, r, true);

        const juce::String name = (processor_ != nullptr)
            ? processor_->getPresetManager().getCurrentPresetName()
            : juce::String("Init Graintable");
        g.setColour(Palette::lcdGreen);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawFittedText(name, r.toNearestInt().reduced(6, 1), juce::Justification::centred, 1, 0.75f);
        return;
    }

    if (style_ == Style::NumericSpinner)
    {
        auto area = getLocalBounds();
        auto lblArea = area.removeFromBottom(12);
        const auto lcd = area.toFloat().withTrimmedRight(22.0f).reduced(1.0f, 2.0f);

        g.setColour(Palette::lcdBg);
        g.fillRoundedRectangle(lcd, 2.0f);
        drawBevelGroove(g, lcd, true);

        int val = minVal_;
        if (apvts_ != nullptr)
            if (const auto* raw = apvts_->getRawParameterValue(paramId_))
                val = std::clamp(static_cast<int>(std::lround(raw->load())), minVal_, maxVal_);

        g.setColour(Palette::lcdGreen);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(juce::String(val), lcd.toNearestInt(), juce::Justification::centred);

        g.setColour(Palette::labelDark);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(labelText_, lblArea, juce::Justification::centred);
        return;
    }

    if (style_ == Style::ModCurveCRT)
    {
        // Recessed forest-green housing strictly behind the square CRT LCD
        const auto well = getLocalBounds().withTrimmedRight(22);
        CustomPanel::drawRecessedGreenWell(g, well, 0x4482u);

        const auto lcd = well.toFloat().reduced(3.5f);
        g.setColour(Palette::lcdBg);
        g.fillRoundedRectangle(lcd, 2.0f);
        drawBevelGroove(g, lcd, true);

        int curveIdx = 0;
        if (apvts_ != nullptr)
            if (const auto* raw = apvts_->getRawParameterValue(paramId_))
                curveIdx = std::clamp(static_cast<int>(std::lround(raw->load())),
                                      0, static_cast<int>(dsp::ModCurve::NumCurves) - 1);
        const auto curve = static_cast<dsp::ModCurve>(curveIdx);

        const auto waveRect = lcd.reduced(4.0f, 4.0f);
        g.setColour(Palette::lcdGrid);
        g.drawHorizontalLine(static_cast<int>(waveRect.getCentreY()), waveRect.getX(), waveRect.getRight());
        g.drawVerticalLine(static_cast<int>(waveRect.getCentreX()), waveRect.getY(), waveRect.getBottom());

        juce::Path p;
        constexpr int pts = 96;
        for (int i = 0; i < pts; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(pts - 1);
            const float yNorm = dsp::Modulator::evaluateStaticCurve(curve, t);
            const float x = waveRect.getX() + t * waveRect.getWidth();
            const float y = waveRect.getCentreY() - yNorm * (waveRect.getHeight() * 0.44f);
            if (i == 0) p.startNewSubPath(x, y);
            else        p.lineTo(x, y);
        }
        g.setColour(Palette::lcdGreen);
        g.strokePath(p, juce::PathStrokeType(1.35f));
        return;
    }

    // OscWaveLCD: wide single-line scanlined CRT + live grain progress cursor
    const auto lcd = getLocalBounds().toFloat().withTrimmedRight(23.0f).reduced(1.0f, 1.5f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(lcd, 2.0f);

    g.setColour(Palette::lcdGrid.withAlpha(0.55f));
    for (float sx = lcd.getX() + 3.0f; sx < lcd.getRight() - 2.0f; sx += 4.0f)
        g.drawVerticalLine(static_cast<int>(sx), lcd.getY() + 2.0f, lcd.getBottom() - 2.0f);
    drawBevelGroove(g, lcd, true);

    if (apvts_ != nullptr && library_ != nullptr)
    {
        int tableIdx = 0;
        if (const auto* raw = apvts_->getRawParameterValue(paramId_))
            tableIdx = std::clamp(static_cast<int>(std::lround(raw->load())),
                                  0, std::max(0, static_cast<int>(library_->size()) - 1));
        const auto& table = library_->getTable(static_cast<std::size_t>(tableIdx));

        g.setColour(Palette::lcdGreen);
        g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
        g.drawFittedText(table.name, lcd.toNearestInt().reduced(7, 2), juce::Justification::centredLeft, 1, 0.72f);

        if (liveGrainPos_ >= 0.0f && table.numGrains() > 1)
        {
            const float normPos = std::clamp(liveGrainPos_ / static_cast<float>(table.numGrains() - 1), 0.0f, 1.0f);
            const float px = lcd.getX() + 4.0f + normPos * (lcd.getWidth() - 10.0f);
            g.setColour(Palette::lcdGreen.withAlpha(0.85f));
            g.fillRect(px, lcd.getBottom() - 3.0f, 5.0f, 2.0f);
        }
    }
}

} // namespace graintable::ui
