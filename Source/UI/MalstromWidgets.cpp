#include "UI/MalstromWidgets.h"
#include "Parameters/ParameterIDs.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace graintable::ui
{

// ==============================================================================
// LabeledKnob
// ==============================================================================
LabeledKnob::LabeledKnob(juce::AudioProcessorValueTreeState& apvts,
                         const char* paramId,
                         const juce::String& labelText,
                         const juce::String& tooltipText,
                         bool bipolar)
{
    slider_.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider_.setPopupDisplayEnabled(true, true, nullptr);
    slider_.setWantsKeyboardFocus(false);
    slider_.setTooltip(tooltipText);
    slider_.getProperties().set("bipolar", bipolar);
    addAndMakeVisible(slider_);

    label_.setText(labelText, juce::dontSendNotification);
    label_.setJustificationType(juce::Justification::centred);
    label_.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    label_.setColour(juce::Label::textColourId, Palette::labelLight);
    addAndMakeVisible(label_);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
}

void LabeledKnob::resized()
{
    auto area = getLocalBounds();
    auto labelArea = area.removeFromBottom(14);
    slider_.setBounds(area);
    label_.setBounds(labelArea);
}

// ==============================================================================
// LabeledVerticalSlider
// ==============================================================================
LabeledVerticalSlider::LabeledVerticalSlider(juce::AudioProcessorValueTreeState& apvts,
                                             const char* paramId,
                                             const juce::String& shortLabel,
                                             const juce::String& tooltipText)
{
    slider_.setSliderStyle(juce::Slider::LinearVertical);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider_.setPopupDisplayEnabled(true, true, nullptr);
    slider_.setWantsKeyboardFocus(false);
    slider_.setTooltip(tooltipText);
    addAndMakeVisible(slider_);

    label_.setText(shortLabel, juce::dontSendNotification);
    label_.setJustificationType(juce::Justification::centred);
    label_.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    label_.setColour(juce::Label::textColourId, Palette::labelLight);
    addAndMakeVisible(label_);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
}

void LabeledVerticalSlider::resized()
{
    auto area = getLocalBounds();
    auto labelArea = area.removeFromBottom(14);
    slider_.setBounds(area);
    label_.setBounds(labelArea);
}

// ==============================================================================
// GraintableDisplay
// ==============================================================================
GraintableDisplay::GraintableDisplay(juce::AudioProcessorValueTreeState& apvts,
                                     const dsp::GraintableLibrary& library,
                                     const char* tableParamId,
                                     const char* indexParamId)
    : apvts_(apvts),
      library_(library),
      tableParamId_(tableParamId),
      indexParamId_(indexParamId)
{
    apvts_.addParameterListener(tableParamId_, this);
    apvts_.addParameterListener(indexParamId_, this);

    for (auto* btn : { &prevBtn_, &nextBtn_ })
    {
        btn->setColour(juce::TextButton::buttonColourId, Palette::panelDark);
        btn->setColour(juce::TextButton::textColourOffId, Palette::amberBright);
        addAndMakeVisible(btn);
    }

    prevBtn_.setTooltip("Previous Graintable");
    nextBtn_.setTooltip("Next Graintable");
    setTooltip("Click to select Graintable by category (Analog, Digital, Metallic, Organic, Vocal-like, Noise, Textures, Experimental)");

    prevBtn_.onClick = [this]() { stepTable(-1); };
    nextBtn_.onClick = [this]() { stepTable(+1); };
}

GraintableDisplay::~GraintableDisplay()
{
    apvts_.removeParameterListener(tableParamId_, this);
    apvts_.removeParameterListener(indexParamId_, this);
}

void GraintableDisplay::setLiveGrainPosition(float pos) noexcept
{
    if (std::abs(pos - liveGrainPos_) > 0.05f)
    {
        liveGrainPos_ = pos;
        repaint();
    }
}

void GraintableDisplay::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<GraintableDisplay>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void GraintableDisplay::stepTable(int delta)
{
    if (auto* param = apvts_.getParameter(tableParamId_))
    {
        const int count = static_cast<int>(library_.size());
        if (count <= 0)
            return;
        const int cur = static_cast<int>(std::lround(param->convertFrom0to1(param->getValue())));
        const int next = (cur + delta + count) % count;
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
    }
}

void GraintableDisplay::showCategoryMenu()
{
    juce::PopupMenu root;
    std::map<juce::String, juce::PopupMenu> categoryMenus;

    int curIdx = 0;
    if (const auto* raw = apvts_.getRawParameterValue(tableParamId_))
        curIdx = static_cast<int>(std::lround(raw->load()));

    for (std::size_t i = 0; i < library_.size(); ++i)
    {
        const auto& t = library_.getTable(i);
        const juce::String catName = dsp::categoryToString(t.category);
        categoryMenus[catName].addItem(static_cast<int>(i) + 1, t.name, true, static_cast<int>(i) == curIdx);
    }

    // Submenus sorted alphabetically by category name (std::map)
    for (const auto& [cat, sub] : categoryMenus)
        root.addSubMenu(cat, sub);

    root.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis = juce::Component::SafePointer<GraintableDisplay>(this)](int result)
    {
        if (safeThis != nullptr && result > 0)
        {
            if (auto* param = safeThis->apvts_.getParameter(safeThis->tableParamId_))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(result - 1)));
        }
    });
}

void GraintableDisplay::mouseUp(const juce::MouseEvent& e)
{
    if (e.mouseWasClicked() && e.x < getWidth() - 42)
        showCategoryMenu();
}

void GraintableDisplay::resized()
{
    auto area = getLocalBounds().reduced(2);
    auto spinCol = area.removeFromRight(36);
    prevBtn_.setBounds(spinCol.removeFromLeft(18).reduced(1));
    nextBtn_.setBounds(spinCol.reduced(1));
}

void GraintableDisplay::paint(juce::Graphics& g)
{
    const auto lcdRect = getLocalBounds().toFloat().withTrimmedRight(40.0f).reduced(1.0f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(lcdRect, 3.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(lcdRect, 3.0f, 1.2f);

    int tableIdx = 0;
    if (const auto* raw = apvts_.getRawParameterValue(tableParamId_))
        tableIdx = std::clamp(static_cast<int>(std::lround(raw->load())), 0, std::max(0, static_cast<int>(library_.size()) - 1));

    float indexParam = 0.0f;
    if (const auto* raw = apvts_.getRawParameterValue(indexParamId_))
        indexParam = raw->load();

    const auto& table = library_.getTable(static_cast<std::size_t>(tableIdx));

    // Waveform preview on right half of LCD
    const auto waveRect = lcdRect.withTrimmedLeft(lcdRect.getWidth() * 0.54f).reduced(4.0f, 4.0f);
    g.setColour(Palette::lcdGrid);
    g.drawRect(waveRect, 1.0f);
    g.drawHorizontalLine(static_cast<int>(waveRect.getCentreY()), waveRect.getX(), waveRect.getRight());

    if (table.numGrains() > 0)
    {
        const float startPos = (indexParam / 127.0f) * static_cast<float>(std::max<std::size_t>(1, table.numGrains() - 1));
        const float drawPos = (liveGrainPos_ >= 0.0f) ? liveGrainPos_ : startPos;
        const std::size_t grainIdx = std::min(static_cast<std::size_t>(std::lround(drawPos)), table.numGrains() - 1);
        const auto& samples = table.grains[grainIdx].mipLevels[0];

        juce::Path wavePath;
        const int steps = std::max(32, static_cast<int>(waveRect.getWidth()));
        for (int px = 0; px < steps; ++px)
        {
            const std::size_t sIdx = static_cast<std::size_t>(
                (static_cast<double>(px) / static_cast<double>(steps - 1)) * static_cast<double>(dsp::Grain::kLength - 1));
            const float x = waveRect.getX() + (static_cast<float>(px) / static_cast<float>(steps - 1)) * waveRect.getWidth();
            const float y = waveRect.getCentreY() - samples[sIdx] * (waveRect.getHeight() * 0.42f);
            if (px == 0)
                wavePath.startNewSubPath(x, y);
            else
                wavePath.lineTo(x, y);
        }
        g.setColour(Palette::amberBright.withAlpha(0.9f));
        g.strokePath(wavePath, juce::PathStrokeType(1.3f));
    }

    // Text readout on left half of LCD
    const auto textRect = lcdRect.withTrimmedRight(lcdRect.getWidth() * 0.46f).reduced(6.0f, 3.0f);
    g.setColour(Palette::amberBright);
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawFittedText(table.name, textRect.toNearestInt().removeFromTop(16), juce::Justification::centredLeft, 1);

    const juce::String meta = juce::String(dsp::categoryToString(table.category))
                            + " | " + juce::String(static_cast<int>(table.numGrains())) + "G "
                            + (table.motionPattern == dsp::MotionPattern::Forward ? "FWD" : "FWD<>BWD");
    g.setColour(Palette::amberGlow.withAlpha(0.85f));
    g.setFont(juce::FontOptions(9.0f));
    g.drawFittedText(meta, textRect.toNearestInt().removeFromBottom(13), juce::Justification::centredLeft, 1);
}

// ==============================================================================
// ModCurveDisplay
// ==============================================================================
ModCurveDisplay::ModCurveDisplay(juce::AudioProcessorValueTreeState& apvts,
                                 const char* curveParamId)
    : apvts_(apvts),
      curveParamId_(curveParamId)
{
    apvts_.addParameterListener(curveParamId_, this);

    for (auto* btn : { &prevBtn_, &nextBtn_ })
    {
        btn->setColour(juce::TextButton::buttonColourId, Palette::panelDark);
        btn->setColour(juce::TextButton::textColourOffId, Palette::amberBright);
        addAndMakeVisible(btn);
    }

    prevBtn_.setTooltip("Previous Modulator Curve");
    nextBtn_.setTooltip("Next Modulator Curve");
    setTooltip("Click to select Modulator LFO / One-Shot Curve");

    prevBtn_.onClick = [this]() { stepCurve(-1); };
    nextBtn_.onClick = [this]() { stepCurve(+1); };
}

ModCurveDisplay::~ModCurveDisplay()
{
    apvts_.removeParameterListener(curveParamId_, this);
}

void ModCurveDisplay::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<ModCurveDisplay>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void ModCurveDisplay::stepCurve(int delta)
{
    if (auto* param = apvts_.getParameter(curveParamId_))
    {
        constexpr int count = static_cast<int>(dsp::ModCurve::NumCurves);
        const int cur = static_cast<int>(std::lround(param->convertFrom0to1(param->getValue())));
        const int next = (cur + delta + count) % count;
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
    }
}

void ModCurveDisplay::showCurveMenu()
{
    juce::PopupMenu menu;
    int cur = 0;
    if (const auto* raw = apvts_.getRawParameterValue(curveParamId_))
        cur = static_cast<int>(std::lround(raw->load()));

    for (int i = 0; i < static_cast<int>(dsp::ModCurve::NumCurves); ++i)
        menu.addItem(i + 1, dsp::Modulator::getCurveName(static_cast<dsp::ModCurve>(i)), true, i == cur);

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis = juce::Component::SafePointer<ModCurveDisplay>(this)](int result)
    {
        if (safeThis != nullptr && result > 0)
        {
            if (auto* param = safeThis->apvts_.getParameter(safeThis->curveParamId_))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(result - 1)));
        }
    });
}

void ModCurveDisplay::mouseUp(const juce::MouseEvent& e)
{
    if (e.mouseWasClicked() && e.x < getWidth() - 40)
        showCurveMenu();
}

void ModCurveDisplay::resized()
{
    auto area = getLocalBounds().reduced(2);
    auto spinCol = area.removeFromRight(36);
    prevBtn_.setBounds(spinCol.removeFromLeft(18).reduced(1));
    nextBtn_.setBounds(spinCol.reduced(1));
}

void ModCurveDisplay::paint(juce::Graphics& g)
{
    const auto lcdRect = getLocalBounds().toFloat().withTrimmedRight(40.0f).reduced(1.0f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(lcdRect, 3.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(lcdRect, 3.0f, 1.2f);

    int curveIdx = 0;
    if (const auto* raw = apvts_.getRawParameterValue(curveParamId_))
        curveIdx = std::clamp(static_cast<int>(std::lround(raw->load())),
                              0, static_cast<int>(dsp::ModCurve::NumCurves) - 1);
    const auto curve = static_cast<dsp::ModCurve>(curveIdx);

    const auto waveRect = lcdRect.withTrimmedBottom(14.0f).reduced(5.0f, 4.0f);
    g.setColour(Palette::lcdGrid);
    g.drawHorizontalLine(static_cast<int>(waveRect.getCentreY()), waveRect.getX(), waveRect.getRight());

    juce::Path p;
    constexpr int pts = 48;
    for (int i = 0; i < pts; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(pts - 1);
        float yNorm = 0.0f;
        switch (curve)
        {
            case dsp::ModCurve::Sine:            yNorm = std::sin(static_cast<float>(dsp::kTwoPi) * t); break;
            case dsp::ModCurve::Triangle:        yNorm = (t < 0.25f) ? 4.0f * t : (t < 0.75f ? 2.0f - 4.0f * t : 4.0f * t - 4.0f); break;
            case dsp::ModCurve::SawUp:           yNorm = 2.0f * t - 1.0f; break;
            case dsp::ModCurve::SawDown:         yNorm = 1.0f - 2.0f * t; break;
            case dsp::ModCurve::Square:          yNorm = (t < 0.5f) ? 1.0f : -1.0f; break;
            case dsp::ModCurve::RandomSH:        yNorm = ((i / 8) % 2 == 0) ? 0.65f : ((i / 8) == 3 ? -0.8f : 0.15f); break;
            case dsp::ModCurve::SoftRandom:      yNorm = 0.7f * std::sin(9.0f * t) * std::cos(4.0f * t); break;
            case dsp::ModCurve::OneShotExpDecay: yNorm = std::exp(-5.0f * t) * (1.0f - t); break;
            case dsp::ModCurve::OneShotRampUp:   yNorm = std::sin(static_cast<float>(dsp::kPi * 0.5) * t); break;
            case dsp::ModCurve::OneShotBell:     yNorm = 0.5f * (1.0f - std::cos(static_cast<float>(dsp::kTwoPi) * t)); break;
            case dsp::ModCurve::NumCurves:       break;
        }
        const float x = waveRect.getX() + t * waveRect.getWidth();
        const float y = waveRect.getCentreY() - yNorm * (waveRect.getHeight() * 0.44f);
        if (i == 0) p.startNewSubPath(x, y);
        else        p.lineTo(x, y);
    }
    g.setColour(Palette::amberBright);
    g.strokePath(p, juce::PathStrokeType(1.5f));

    g.setColour(Palette::amberGlow);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawFittedText(dsp::Modulator::getCurveName(curve),
                     lcdRect.toNearestInt().removeFromBottom(14).reduced(4, 0),
                     juce::Justification::centred, 1);
}

// ==============================================================================
// ModeSelectorLEDGroup
// ==============================================================================
ModeSelectorLEDGroup::ModeSelectorLEDGroup(juce::AudioProcessorValueTreeState& apvts,
                                           const char* paramId,
                                           const juce::StringArray& modeNames,
                                           const juce::String& tooltipText)
    : apvts_(apvts),
      paramId_(paramId),
      modeNames_(modeNames)
{
    apvts_.addParameterListener(paramId_, this);
    setTooltip(tooltipText);

    cycleBtn_.setColour(juce::TextButton::buttonColourId, Palette::panelDark);
    cycleBtn_.setColour(juce::TextButton::textColourOffId, Palette::labelLight);
    cycleBtn_.setTooltip(tooltipText + " (Click Mode or any option name)");
    cycleBtn_.onClick = [this]()
    {
        if (modeNames_.size() > 0)
            setModeIndex((getModeIndex() + 1) % modeNames_.size());
    };
    addAndMakeVisible(cycleBtn_);
}

ModeSelectorLEDGroup::~ModeSelectorLEDGroup()
{
    apvts_.removeParameterListener(paramId_, this);
}

void ModeSelectorLEDGroup::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<ModeSelectorLEDGroup>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

int ModeSelectorLEDGroup::getModeIndex() const
{
    if (const auto* raw = apvts_.getRawParameterValue(paramId_))
        return std::clamp(static_cast<int>(std::lround(raw->load())), 0, std::max(0, modeNames_.size() - 1));
    return 0;
}

void ModeSelectorLEDGroup::setModeIndex(int idx)
{
    if (auto* param = apvts_.getParameter(paramId_))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(idx)));
}

void ModeSelectorLEDGroup::resized()
{
    auto area = getLocalBounds();
    cycleBtn_.setBounds(area.removeFromBottom(20).reduced(1));
    itemRects_.clear();
    if (modeNames_.isEmpty())
        return;

    const int rowH = area.getHeight() / modeNames_.size();
    for (int i = 0; i < modeNames_.size(); ++i)
        itemRects_.push_back(area.removeFromTop(rowH).reduced(1));
}

void ModeSelectorLEDGroup::mouseUp(const juce::MouseEvent& e)
{
    for (std::size_t i = 0; i < itemRects_.size(); ++i)
    {
        if (itemRects_[i].contains(e.getPosition()))
        {
            setModeIndex(static_cast<int>(i));
            return;
        }
    }
}

void ModeSelectorLEDGroup::paint(juce::Graphics& g)
{
    const auto listArea = getLocalBounds().withTrimmedBottom(22).toFloat();
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(listArea, 3.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(listArea, 3.0f, 1.0f);

    const int activeIdx = getModeIndex();
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));

    for (int i = 0; i < static_cast<int>(itemRects_.size()); ++i)
    {
        const bool isActive = (i == activeIdx);
        const auto r = itemRects_[static_cast<std::size_t>(i)];
        if (isActive)
        {
            g.setColour(Palette::amberGlow.withAlpha(0.22f));
            g.fillRoundedRectangle(r.toFloat(), 2.0f);
        }
        g.setColour(isActive ? Palette::amberBright : Palette::amberDim.brighter(0.35f));
        g.drawFittedText(modeNames_[i], r.reduced(4, 0), juce::Justification::centredLeft, 1);
    }
}

// ==============================================================================
// ThreeWayABSwitch
// ==============================================================================
ThreeWayABSwitch::ThreeWayABSwitch(juce::AudioProcessorValueTreeState& apvts,
                                   const char* paramId,
                                   const juce::String& tooltipText)
    : apvts_(apvts),
      paramId_(paramId)
{
    apvts_.addParameterListener(paramId_, this);
    setTooltip(tooltipText);
}

ThreeWayABSwitch::~ThreeWayABSwitch()
{
    apvts_.removeParameterListener(paramId_, this);
}

void ThreeWayABSwitch::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<ThreeWayABSwitch>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

int ThreeWayABSwitch::getSelection() const
{
    if (const auto* raw = apvts_.getRawParameterValue(paramId_))
        return std::clamp(static_cast<int>(std::lround(raw->load())), 0, 2);
    return 1;
}

void ThreeWayABSwitch::setSelection(int idx)
{
    if (auto* param = apvts_.getParameter(paramId_))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(std::clamp(idx, 0, 2))));
}

void ThreeWayABSwitch::mouseUp(const juce::MouseEvent& e)
{
    const float relY = static_cast<float>(e.y) / static_cast<float>(std::max(1, getHeight()));
    if (relY < 0.33f)      setSelection(0);
    else if (relY < 0.67f) setSelection(1);
    else                   setSelection(2);
}

void ThreeWayABSwitch::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced(1.0f);
    const int sel = getSelection();
    const char* labels[3] = { "A", "A+B", "B" };

    g.setColour(Palette::panelDark);
    g.fillRoundedRectangle(b, 3.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(b, 3.0f, 1.0f);

    const float rowH = b.getHeight() / 3.0f;
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    for (int i = 0; i < 3; ++i)
    {
        const auto row = juce::Rectangle<float>(b.getX() + 2.0f, b.getY() + i * rowH + 1.0f,
                                                b.getWidth() - 4.0f, rowH - 2.0f);
        if (i == sel)
        {
            g.setColour(Palette::amberGlow);
            g.fillRoundedRectangle(row, 2.0f);
            g.setColour(Palette::lcdBg);
        }
        else
        {
            g.setColour(Palette::labelMuted);
        }
        g.drawFittedText(labels[i], row.toNearestInt(), juce::Justification::centred, 1);
    }
}

// ==============================================================================
// PitchModWheelControl
// ==============================================================================
PitchModWheelControl::PitchModWheelControl(bool isPitchBend, std::function<void(float)> onChange)
    : isPitchBend_(isPitchBend),
      onChange_(std::move(onChange))
{
    setTooltip(isPitchBend ? "Pitch Bend Wheel (springs to center on release; mirrors MIDI Pitch Bend)"
                           : "Modulation Wheel (mirrors MIDI CC1)");
}

void PitchModWheelControl::setExternalValue(float value) noexcept
{
    if (isDragging_)
        return;

    const float clamped = isPitchBend_ ? std::clamp(value, -1.0f, 1.0f) : std::clamp(value, 0.0f, 1.0f);
    if (std::abs(clamped - value_) > 0.005f)
    {
        value_ = clamped;
        repaint();
    }
}

void PitchModWheelControl::updateFromY(float y)
{
    const float h = static_cast<float>(std::max(1, getHeight() - 8));
    const float norm = 1.0f - std::clamp((y - 4.0f) / h, 0.0f, 1.0f);
    value_ = isPitchBend_ ? (norm * 2.0f - 1.0f) : norm;
    if (onChange_)
        onChange_(value_);
    repaint();
}

void PitchModWheelControl::mouseDown(const juce::MouseEvent& e)
{
    isDragging_ = true;
    updateFromY(static_cast<float>(e.y));
}

void PitchModWheelControl::mouseDrag(const juce::MouseEvent& e)
{
    updateFromY(static_cast<float>(e.y));
}

void PitchModWheelControl::mouseUp(const juce::MouseEvent&)
{
    isDragging_ = false;
    if (isPitchBend_)
    {
        value_ = 0.0f;
        if (onChange_)
            onChange_(0.0f);
        repaint();
    }
}

void PitchModWheelControl::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(b, 3.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(b, 3.0f, 1.2f);

    // Draw ribbed hardware wheel ridges
    const auto wheelRect = b.reduced(4.0f, 4.0f);
    g.setColour(Palette::panelDark);
    g.fillRoundedRectangle(wheelRect, 2.0f);

    const float normPos = isPitchBend_ ? (0.5f * (value_ + 1.0f)) : value_;
    const float notchY = wheelRect.getBottom() - normPos * wheelRect.getHeight();

    g.setColour(Palette::labelMuted.withAlpha(0.25f));
    for (float y = wheelRect.getY() + 3.0f; y < wheelRect.getBottom() - 2.0f; y += 5.0f)
        g.drawHorizontalLine(static_cast<int>(y), wheelRect.getX() + 2.0f, wheelRect.getRight() - 2.0f);

    // Bright amber notch
    const auto notch = juce::Rectangle<float>(wheelRect.getX() + 1.0f, notchY - 3.5f,
                                              wheelRect.getWidth() - 2.0f, 7.0f);
    g.setColour(Palette::amberBright);
    g.fillRoundedRectangle(notch, 1.5f);
}

// ==============================================================================
// RoutingDiagramPanel
// ==============================================================================
RoutingDiagramPanel::RoutingDiagramPanel(juce::AudioProcessorValueTreeState& apvts)
    : apvts_(apvts)
{
    for (const char* id : { params::routeOscAToA, params::routeOscAToB, params::routeOscBToA,
                            params::routeOscBToB, params::routeFilterBToA })
        apvts_.addParameterListener(id, this);

    btnOscAToA_.setTooltip("Route Osc A -> Shaper / Filter A");
    btnOscAToB_.setTooltip("Route Osc A -> Filter B (allows parallel dual-filter processing)");
    btnOscBToA_.setTooltip("Route Osc B -> Shaper / Filter A (when Osc B -> Filter B is off)");
    btnOscBToB_.setTooltip("Route Osc B -> Filter B");
    btnFltBToA_.setTooltip("Route Filter B output -> Shaper / Filter A in series");

    for (auto* b : { &btnOscAToA_, &btnOscAToB_, &btnOscBToA_, &btnOscBToB_, &btnFltBToA_ })
        addAndMakeVisible(b);

    attAToA_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeOscAToA, btnOscAToA_);
    attAToB_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeOscAToB, btnOscAToB_);
    attBToA_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeOscBToA, btnOscBToA_);
    attBToB_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeOscBToB, btnOscBToB_);
    attFBToA_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeFilterBToA, btnFltBToA_);
}

RoutingDiagramPanel::~RoutingDiagramPanel()
{
    for (const char* id : { params::routeOscAToA, params::routeOscAToB, params::routeOscBToA,
                            params::routeOscBToB, params::routeFilterBToA })
        apvts_.removeParameterListener(id, this);
}

void RoutingDiagramPanel::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<RoutingDiagramPanel>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

bool RoutingDiagramPanel::getParamBool(const char* id) const
{
    if (const auto* raw = apvts_.getRawParameterValue(id))
        return raw->load() >= 0.5f;
    return false;
}

void RoutingDiagramPanel::resized()
{
    auto area = getLocalBounds().reduced(6, 20);
    auto topRow = area.removeFromTop(26);
    btnOscAToA_.setBounds(topRow.removeFromLeft(62).reduced(2));
    btnOscAToB_.setBounds(topRow.removeFromLeft(62).reduced(2));
    btnOscBToB_.setBounds(topRow.removeFromRight(62).reduced(2));

    auto botRow = area.removeFromBottom(26);
    btnOscBToA_.setBounds(botRow.removeFromLeft(62).reduced(2));
    btnFltBToA_.setBounds(botRow.removeFromRight(68).reduced(2));
}

void RoutingDiagramPanel::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(Palette::panelInset);
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(b, 4.0f, 1.0f);

    g.setColour(Palette::labelLight);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("ROUTING MATRIX", b.toNearestInt().removeFromTop(18).reduced(6, 2), juce::Justification::centredLeft);

    // Draw live signal path schematic in middle band
    const auto mid = b.reduced(10.0f, 0.0f).withTop(b.getCentreY() - 10.0f).withHeight(22.0f);
    const bool aToA = getParamBool(params::routeOscAToA);
    const bool aToB = getParamBool(params::routeOscAToB);
    const bool bToB = getParamBool(params::routeOscBToB);
    const bool bToA = getParamBool(params::routeOscBToA) && !bToB;
    const bool fbToA = getParamBool(params::routeFilterBToA);

    auto drawBus = [&](float x1, float y1, float x2, float y2, bool active)
    {
        g.setColour(active ? Palette::amberBright : Palette::amberDim.withAlpha(0.5f));
        g.drawLine(x1, y1, x2, y2, active ? 2.2f : 1.0f);
    };

    const float xL = mid.getX();
    const float xM = mid.getCentreX();
    const float xR = mid.getRight();
    const float yTop = mid.getY() + 3.0f;
    const float yBot = mid.getBottom() - 3.0f;

    drawBus(xL, yTop, xM - 8.0f, yTop, aToA);          // Osc A -> Bus A
    drawBus(xL, yTop, xM - 8.0f, yBot, aToB);          // Osc A -> Bus B
    drawBus(xL, yBot, xM - 8.0f, yBot, bToB);          // Osc B -> Bus B
    drawBus(xL, yBot, xM - 8.0f, yTop, bToA);          // Osc B -> Bus A
    drawBus(xM + 8.0f, yBot, xR, yTop, fbToA);         // Filter B -> Filter A
    drawBus(xM + 8.0f, yTop, xR, yTop, aToA || bToA || fbToA); // Bus A -> Out A
    drawBus(xM + 8.0f, yBot, xR, yBot, (aToB || bToB) && !fbToA); // Bus B -> Out B

    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
    g.setColour(Palette::labelMuted);
    g.drawText("SHP/FA", static_cast<int>(xM - 22), static_cast<int>(yTop - 7), 44, 14, juce::Justification::centred);
    g.drawText("FLT B",  static_cast<int>(xM - 22), static_cast<int>(yBot - 7), 44, 14, juce::Justification::centred);
}

// ==============================================================================
// PresetBar
// ==============================================================================
PresetBar::PresetBar(GraintableSynthProcessor& processor)
    : processor_(processor)
{
    for (auto* btn : { &prevBtn_, &nextBtn_, &presetMenuBtn_, &initBtn_, &saveBtn_, &loadBtn_ })
    {
        btn->setColour(juce::TextButton::buttonColourId, Palette::panelDark);
        btn->setColour(juce::TextButton::textColourOffId, Palette::amberBright);
        addAndMakeVisible(btn);
    }

    initBtn_.setColour(juce::TextButton::textColourOffId, Palette::labelLight);
    saveBtn_.setColour(juce::TextButton::textColourOffId, Palette::labelLight);
    loadBtn_.setColour(juce::TextButton::textColourOffId, Palette::labelLight);

    prevBtn_.setTooltip("Previous Preset");
    nextBtn_.setTooltip("Next Preset");
    presetMenuBtn_.setTooltip("Browse Factory & User Presets by category");
    initBtn_.setTooltip("Reset patch to Init Graintable");
    saveBtn_.setTooltip("Save current patch as .gtpreset JSON file");
    loadBtn_.setTooltip("Load a .gtpreset JSON file from disk");

    prevBtn_.onClick = [this]()
    {
        auto& pm = processor_.getPresetManager();
        const int count = pm.getNumPresets();
        if (count > 0)
        {
            pm.loadPreset((pm.getCurrentPresetIndex() - 1 + count) % count);
            refreshDisplay();
        }
    };

    nextBtn_.onClick = [this]()
    {
        auto& pm = processor_.getPresetManager();
        const int count = pm.getNumPresets();
        if (count > 0)
        {
            pm.loadPreset((pm.getCurrentPresetIndex() + 1) % count);
            refreshDisplay();
        }
    };

    presetMenuBtn_.onClick = [this]() { showPresetMenu(); };
    initBtn_.onClick = [this]() { processor_.getPresetManager().initPatch(); refreshDisplay(); };
    saveBtn_.onClick = [this]() { savePresetDialog(); };
    loadBtn_.onClick = [this]() { loadPresetDialog(); };

    refreshDisplay();
}

void PresetBar::refreshDisplay()
{
    const auto& pm = processor_.getPresetManager();
    presetMenuBtn_.setButtonText(pm.getCurrentPresetCategory() + " : " + pm.getCurrentPresetName());
    repaint();
}

void PresetBar::updateTelemetry(const TelemetrySnapshot& snap)
{
    if (snap.midiNoteOnCount != lastMidiSeen_)
    {
        lastMidiSeen_ = snap.midiNoteOnCount;
        midiLedGlow_ = 1.0f;
    }
    else
    {
        midiLedGlow_ = std::max(0.0f, midiLedGlow_ - 0.14f);
    }
    lastTelemetry_ = snap;
    repaint();
}

void PresetBar::showPresetMenu()
{
    auto& pm = processor_.getPresetManager();
    pm.rescanUserPresets();

    juce::PopupMenu root;
    std::map<juce::String, juce::PopupMenu> categories;
    for (int i = 0; i < pm.getNumPresets(); ++i)
    {
        const auto& p = pm.getPreset(i);
        categories[p.category].addItem(i + 1, p.name, true, i == pm.getCurrentPresetIndex());
    }

    for (const auto& [cat, sub] : categories)
        root.addSubMenu(cat, sub);

    root.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetMenuBtn_),
                       [safeThis = juce::Component::SafePointer<PresetBar>(this)](int res)
    {
        if (safeThis != nullptr && res > 0)
        {
            safeThis->processor_.getPresetManager().loadPreset(res - 1);
            safeThis->refreshDisplay();
        }
    });
}

void PresetBar::savePresetDialog()
{
    auto userDir = processor_.getPresetManager().getUserPresetsDirectory();
    userDir.createDirectory();

    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Save Graintable Preset",
        userDir.getChildFile("MyPreset.gtpreset"),
        "*.gtpreset");

    fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis = juce::Component::SafePointer<PresetBar>(this)](const juce::FileChooser& fc)
    {
        if (safeThis == nullptr)
            return;
        const auto f = fc.getResult();
        if (f != juce::File())
        {
            const auto target = f.hasFileExtension(".gtpreset") ? f : f.withFileExtension(".gtpreset");
            safeThis->processor_.getPresetManager().savePresetToFile(
                target, target.getFileNameWithoutExtension(), "User");
            safeThis->refreshDisplay();
        }
    });
}

void PresetBar::loadPresetDialog()
{
    auto userDir = processor_.getPresetManager().getUserPresetsDirectory();
    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Load Graintable Preset",
        userDir.isDirectory() ? userDir : juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.gtpreset");

    fileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis = juce::Component::SafePointer<PresetBar>(this)](const juce::FileChooser& fc)
    {
        if (safeThis == nullptr)
            return;
        const auto f = fc.getResult();
        if (f.existsAsFile())
        {
            safeThis->processor_.getPresetManager().loadPresetFromFile(f);
            safeThis->refreshDisplay();
        }
    });
}

void PresetBar::resized()
{
    auto area = getLocalBounds().reduced(6, 4);
    area.removeFromLeft(220); // Title brand zone
    prevBtn_.setBounds(area.removeFromLeft(24).reduced(1));
    presetMenuBtn_.setBounds(area.removeFromLeft(260).reduced(1));
    nextBtn_.setBounds(area.removeFromLeft(24).reduced(1));
    area.removeFromLeft(8);
    initBtn_.setBounds(area.removeFromLeft(44).reduced(1));
    saveBtn_.setBounds(area.removeFromLeft(46).reduced(1));
    loadBtn_.setBounds(area.removeFromLeft(46).reduced(1));
}

void PresetBar::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour(Palette::panelDark);
    g.fillRect(b);
    g.setColour(Palette::borderDark);
    g.drawLine(0.0f, b.getBottom() - 1.0f, b.getWidth(), b.getBottom() - 1.0f, 1.5f);

    // Brand plaque
    g.setColour(Palette::amberBright);
    g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
    g.drawText("GRAINTABLE SYNTHESIZER", 12, 4, 210, 26, juce::Justification::centredLeft);

    // Right-side telemetry: MIDI LED + Voices + Stereo Peak Meter
    const int rightX = getWidth() - 250;
    const float ledX = static_cast<float>(rightX);
    const float ledY = b.getCentreY();
    g.setColour(midiLedGlow_ > 0.05f ? Palette::ledRed.interpolatedWith(Palette::amberBright, midiLedGlow_)
                                     : Palette::amberDim.darker(0.3f));
    g.fillEllipse(ledX - 4.5f, ledY - 4.5f, 9.0f, 9.0f);
    g.setColour(Palette::labelMuted);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("MIDI", rightX + 8, 6, 34, 22, juce::Justification::centredLeft);

    const juce::String vText = "VOICES: " + juce::String(lastTelemetry_.activeVoices);
    g.setColour(Palette::amberBright);
    g.drawText(vText, rightX + 46, 6, 72, 22, juce::Justification::centredLeft);

    // Stereo L/R meters
    const auto meterL = juce::Rectangle<float>(static_cast<float>(rightX + 124), 10.0f, 110.0f, 6.0f);
    const auto meterR = juce::Rectangle<float>(static_cast<float>(rightX + 124), 19.0f, 110.0f, 6.0f);
    for (const auto& [rect, lvl] : { std::pair{meterL, lastTelemetry_.peakLeft}, std::pair{meterR, lastTelemetry_.peakRight} })
    {
        g.setColour(Palette::lcdBg);
        g.fillRect(rect);
        const float fillW = std::clamp(lvl, 0.0f, 1.0f) * rect.getWidth();
        g.setColour(lvl > 0.92f ? Palette::ledRed : Palette::ledGreen);
        g.fillRect(rect.withWidth(fillW));
    }
}

} // namespace graintable::ui
