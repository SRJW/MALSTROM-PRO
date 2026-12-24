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
                         bool bipolar,
                         int knobColorTag)
{
    slider_.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider_.setPopupDisplayEnabled(true, true, nullptr);
    slider_.setWantsKeyboardFocus(false);
    slider_.setTooltip(tooltipText);
    slider_.getProperties().set("bipolar", bipolar);
    slider_.getProperties().set("knobColor", knobColorTag);
    addAndMakeVisible(slider_);

    label_.setText(labelText, juce::dontSendNotification);
    label_.setJustificationType(juce::Justification::centred);
    label_.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    label_.setColour(juce::Label::textColourId, Palette::labelDark);
    addAndMakeVisible(label_);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
}

void LabeledKnob::resized()
{
    auto area = getLocalBounds();
    auto labelArea = area.removeFromBottom(12);
    slider_.setBounds(area);
    label_.setBounds(labelArea);
}

// ==============================================================================
// LabeledVerticalSlider
// ==============================================================================
LabeledVerticalSlider::LabeledVerticalSlider(juce::AudioProcessorValueTreeState& apvts,
                                             const char* paramId,
                                             const juce::String& shortLabel,
                                             const juce::String& tooltipText,
                                             bool inGreenWell)
{
    slider_.setSliderStyle(juce::Slider::LinearVertical);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider_.setPopupDisplayEnabled(true, true, nullptr);
    slider_.setWantsKeyboardFocus(false);
    slider_.setTooltip(tooltipText);
    slider_.getProperties().set("inGreenWell", inGreenWell);
    addAndMakeVisible(slider_);

    label_.setText(shortLabel, juce::dontSendNotification);
    label_.setJustificationType(juce::Justification::centred);
    label_.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    label_.setColour(juce::Label::textColourId, inGreenWell ? Palette::labelLight : Palette::labelDark);
    addAndMakeVisible(label_);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
}

void LabeledVerticalSlider::resized()
{
    auto area = getLocalBounds();
    auto labelArea = area.removeFromBottom(12);
    slider_.setBounds(area);
    label_.setBounds(labelArea);
}

// ==============================================================================
// NumericSpinnerDisplay
// ==============================================================================
NumericSpinnerDisplay::NumericSpinnerDisplay(juce::AudioProcessorValueTreeState& apvts,
                                             const char* paramId,
                                             const juce::String& labelText,
                                             int minVal,
                                             int maxVal,
                                             const juce::String& tooltipText)
    : apvts_(apvts),
      paramId_(paramId),
      labelText_(labelText),
      minVal_(minVal),
      maxVal_(maxVal)
{
    apvts_.addParameterListener(paramId_, this);
    setTooltip(tooltipText);

    for (auto* btn : { &upBtn_, &downBtn_ })
    {
        btn->setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
    }

    upBtn_.setTooltip(tooltipText + " (+1)");
    downBtn_.setTooltip(tooltipText + " (-1)");
    upBtn_.onClick = [this]() { stepValue(+1); };
    downBtn_.onClick = [this]() { stepValue(-1); };
}

NumericSpinnerDisplay::~NumericSpinnerDisplay()
{
    apvts_.removeParameterListener(paramId_, this);
}

void NumericSpinnerDisplay::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<NumericSpinnerDisplay>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void NumericSpinnerDisplay::stepValue(int delta)
{
    if (auto* param = apvts_.getParameter(paramId_))
    {
        const int cur = static_cast<int>(std::lround(param->convertFrom0to1(param->getValue())));
        const int next = std::clamp(cur + delta, minVal_, maxVal_);
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
    }
}

void NumericSpinnerDisplay::resized()
{
    auto area = getLocalBounds();
    area.removeFromBottom(12); // bottom label
    auto spinCol = area.removeFromRight(20).reduced(1, 2);
    const int halfH = spinCol.getHeight() / 2;
    upBtn_.setBounds(spinCol.removeFromTop(halfH).reduced(0, 1));
    downBtn_.setBounds(spinCol.reduced(0, 1));
}

void NumericSpinnerDisplay::paint(juce::Graphics& g)
{
    auto area = getLocalBounds();
    auto lblArea = area.removeFromBottom(12);
    const auto lcdRect = area.toFloat().withTrimmedRight(22.0f).reduced(1.0f, 3.0f);

    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(lcdRect, 2.0f);
    drawBevelGroove(g, lcdRect, true);

    int val = minVal_;
    if (const auto* raw = apvts_.getRawParameterValue(paramId_))
        val = std::clamp(static_cast<int>(std::lround(raw->load())), minVal_, maxVal_);

    g.setColour(Palette::lcdGreen);
    g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    g.drawText(juce::String(val), lcdRect.toNearestInt(), juce::Justification::centred);

    g.setColour(Palette::labelDark);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText(labelText_, lblArea, juce::Justification::centred);
}

// ==============================================================================
// GraintableDisplay (Classic Malström single-line dark scanlined green LCD + up/down)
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
        btn->setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
    }

    prevBtn_.setTooltip("Previous Graintable");
    nextBtn_.setTooltip("Next Graintable");
    setTooltip("Click to select Graintable by category (48 original waves)");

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
    if (e.mouseWasClicked() && e.x < getWidth() - 24)
        showCategoryMenu();
}

void GraintableDisplay::resized()
{
    auto area = getLocalBounds().reduced(1);
    auto spinCol = area.removeFromRight(20);
    const int halfH = spinCol.getHeight() / 2;
    prevBtn_.setBounds(spinCol.removeFromTop(halfH).reduced(0, 1));
    nextBtn_.setBounds(spinCol.reduced(0, 1));
}

void GraintableDisplay::paint(juce::Graphics& g)
{
    const auto lcdRect = getLocalBounds().toFloat().withTrimmedRight(23.0f).reduced(1.0f, 1.5f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(lcdRect, 2.0f);

    // Subtle vertical CRT cell texture inside LCD just like Reason Malström
    g.setColour(Palette::lcdGrid.withAlpha(0.55f));
    for (float sx = lcdRect.getX() + 3.0f; sx < lcdRect.getRight() - 2.0f; sx += 4.0f)
        g.drawVerticalLine(static_cast<int>(sx), lcdRect.getY() + 2.0f, lcdRect.getBottom() - 2.0f);

    drawBevelGroove(g, lcdRect, true);

    int tableIdx = 0;
    if (const auto* raw = apvts_.getRawParameterValue(tableParamId_))
        tableIdx = std::clamp(static_cast<int>(std::lround(raw->load())), 0, std::max(0, static_cast<int>(library_.size()) - 1));

    const auto& table = library_.getTable(static_cast<std::size_t>(tableIdx));

    g.setColour(Palette::lcdGreen);
    g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
    g.drawFittedText(table.name, lcdRect.toNearestInt().reduced(7, 2), juce::Justification::centredLeft, 1, 0.72f);

    // Subtle live grain scan indicator strip at bottom edge when playing
    if (liveGrainPos_ >= 0.0f && table.numGrains() > 1)
    {
        const float normPos = std::clamp(liveGrainPos_ / static_cast<float>(table.numGrains() - 1), 0.0f, 1.0f);
        const float px = lcdRect.getX() + 4.0f + normPos * (lcdRect.getWidth() - 10.0f);
        g.setColour(Palette::lcdGreen.withAlpha(0.85f));
        g.fillRect(px, lcdRect.getBottom() - 3.0f, 5.0f, 2.0f);
    }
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
        btn->setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
    }

    prevBtn_.setTooltip("Previous Modulator Curve");
    nextBtn_.setTooltip("Next Modulator Curve");
    setTooltip("Click to select Modulator Curve (24 Malstrom shapes)");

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
    if (e.mouseWasClicked() && e.x < getWidth() - 24)
        showCurveMenu();
}

void ModCurveDisplay::resized()
{
    auto area = getLocalBounds().reduced(1);
    auto spinCol = area.removeFromRight(20).reduced(0, 6);
    const int halfH = spinCol.getHeight() / 2;
    prevBtn_.setBounds(spinCol.removeFromTop(halfH).reduced(0, 1));
    nextBtn_.setBounds(spinCol.reduced(0, 1));
}

void ModCurveDisplay::paint(juce::Graphics& g)
{
    const auto lcdRect = getLocalBounds().toFloat().withTrimmedRight(24.0f).reduced(1.0f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(lcdRect, 2.0f);
    drawBevelGroove(g, lcdRect, true);

    int curveIdx = 0;
    if (const auto* raw = apvts_.getRawParameterValue(curveParamId_))
        curveIdx = std::clamp(static_cast<int>(std::lround(raw->load())),
                              0, static_cast<int>(dsp::ModCurve::NumCurves) - 1);
    const auto curve = static_cast<dsp::ModCurve>(curveIdx);

    const auto waveRect = lcdRect.reduced(5.0f, 5.0f);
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
        const float y = waveRect.getCentreY() - yNorm * (waveRect.getHeight() * 0.45f);
        if (i == 0) p.startNewSubPath(x, y);
        else        p.lineTo(x, y);
    }
    g.setColour(Palette::lcdGreen);
    g.strokePath(p, juce::PathStrokeType(1.4f));

    g.setColour(Palette::lcdGreenDim.brighter(0.35f));
    g.setFont(juce::FontOptions(7.8f, juce::Font::bold));
    g.drawFittedText(dsp::Modulator::getCurveName(curve),
                     lcdRect.toNearestInt().removeFromBottom(11).reduced(3, 0),
                     juce::Justification::centredRight, 1);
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

    cycleBtn_.getProperties().set("hardwareModeBtn", true);
    cycleBtn_.setWantsKeyboardFocus(false);
    cycleBtn_.setTooltip(tooltipText + " (Click mode button or any label)");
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
    cycleBtn_.setBounds(area.removeFromBottom(25).withWidth(std::min(area.getWidth(), 40)));
    area.removeFromBottom(2);

    itemRects_.clear();
    if (modeNames_.isEmpty())
        return;

    const int rowH = std::max(12, area.getHeight() / modeNames_.size());
    for (int i = 0; i < modeNames_.size(); ++i)
        itemRects_.push_back(area.removeFromTop(rowH));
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
    const int activeIdx = getModeIndex();
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));

    for (int i = 0; i < static_cast<int>(itemRects_.size()); ++i)
    {
        const bool isActive = (i == activeIdx);
        const auto r = itemRects_[static_cast<std::size_t>(i)];

        const float dotX = static_cast<float>(r.getX() + 5);
        const float dotY = static_cast<float>(r.getCentreY());
        g.setColour(Palette::labelDark);
        g.fillEllipse(dotX - 3.3f, dotY - 3.3f, 6.6f, 6.6f);
        g.setColour(isActive ? Palette::amberBright : Palette::amberDim);
        g.fillEllipse(dotX - 2.3f, dotY - 2.3f, 4.6f, 4.6f);

        g.setColour(Palette::labelDark);
        g.drawFittedText(modeNames_[i], r.withTrimmedLeft(11), juce::Justification::centredLeft, 1, 0.78f);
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
    const auto raw = getLocalBounds().toFloat().reduced(1.0f);
    const auto b = raw.withSizeKeepingCentre(std::min(raw.getWidth(), 24.0f), std::min(raw.getHeight(), 44.0f));
    const int sel = getSelection();
    const float rowH = b.getHeight() / 3.0f;

    const float lblW = 10.0f;
    g.setColour(Palette::labelDark);
    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
    g.drawText("A", static_cast<int>(b.getX()), static_cast<int>(b.getY()), static_cast<int>(lblW), static_cast<int>(rowH), juce::Justification::centred);
    g.drawHorizontalLine(static_cast<int>(b.getCentreY()), b.getX() + 2.0f, b.getX() + lblW - 2.0f);
    g.drawText("B", static_cast<int>(b.getX()), static_cast<int>(b.getY() + 2.0f * rowH), static_cast<int>(lblW), static_cast<int>(rowH), juce::Justification::centred);

    const auto slot = juce::Rectangle<float>(b.getX() + lblW + 1.0f, b.getY() + 2.0f,
                                             11.0f, b.getHeight() - 4.0f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(slot, slot.getWidth() * 0.45f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(slot, slot.getWidth() * 0.45f, 1.0f);

    const float thumbH = slot.getHeight() * 0.36f;
    const float thumbY = slot.getY() + static_cast<float>(sel) * ((slot.getHeight() - thumbH) * 0.5f);
    const auto thumb = juce::Rectangle<float>(slot.getX() + 1.5f, thumbY, slot.getWidth() - 3.0f, thumbH);
    g.setColour(Palette::knobRing.brighter(0.25f));
    g.fillEllipse(thumb);
    g.setColour(Palette::knobBody);
    g.fillEllipse(thumb.reduced(1.3f));
}

// ==============================================================================
// PitchModWheelControl (3D Cylindrical Knurled Hardware Wheels)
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
    const auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(b, 2.5f);
    drawBevelGroove(g, b, true);

    const auto wheelRect = b.reduced(3.0f, 3.0f);

    // 3D vertical cylindrical sheen
    juce::ColourGradient cylGrad(juce::Colour(0xff101410), wheelRect.getX(), wheelRect.getY(),
                                 juce::Colour(0xff101410), wheelRect.getX(), wheelRect.getBottom(), false);
    cylGrad.addColour(0.28, juce::Colour(0xff343c32));
    cylGrad.addColour(0.50, juce::Colour(0xff626c5e));
    cylGrad.addColour(0.72, juce::Colour(0xff343c32));
    g.setGradientFill(cylGrad);
    g.fillRoundedRectangle(wheelRect, 1.5f);

    // Subtle metallic side rim
    g.setColour(Palette::borderLight.withAlpha(0.22f));
    g.drawVerticalLine(static_cast<int>(wheelRect.getX() + 1.0f), wheelRect.getY() + 2.0f, wheelRect.getBottom() - 2.0f);

    // Fine knurled ridges across the wheel cylinder
    for (float y = wheelRect.getY() + 3.0f; y < wheelRect.getBottom() - 2.0f; y += 3.5f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(y), wheelRect.getX() + 1.0f, wheelRect.getRight() - 1.0f);
        g.setColour(Palette::borderLight.withAlpha(0.14f));
        g.drawHorizontalLine(static_cast<int>(y + 1.0f), wheelRect.getX() + 2.0f, wheelRect.getRight() - 2.0f);
    }

    // Active position notch groove
    const float normPos = isPitchBend_ ? (0.5f * (value_ + 1.0f)) : value_;
    const float notchY = wheelRect.getBottom() - 4.0f - normPos * std::max(4.0f, wheelRect.getHeight() - 8.0f);
    const auto notch = juce::Rectangle<float>(wheelRect.getX() + 1.0f, notchY - 2.5f,
                                              wheelRect.getWidth() - 2.0f, 5.0f);
    g.setColour(Palette::labelDark);
    g.fillRect(notch.expanded(0.0f, 1.0f));
    g.setColour(Palette::knobCream);
    g.fillRoundedRectangle(notch, 1.0f);
}

// ==============================================================================
// RoutingDiagramPanel (vertical signal routing spine between Oscs & Shaper/Filters)
// ==============================================================================
RoutingDiagramPanel::RoutingDiagramPanel(juce::AudioProcessorValueTreeState& apvts)
    : apvts_(apvts)
{
    for (const char* id : { params::routeOscAToA, params::routeOscAToB, params::routeOscBToB })
        apvts_.addParameterListener(id, this);

    btnOscAToA_.setTooltip("Route Osc A -> Shaper / Filter A");
    btnOscAToB_.setTooltip("Route Osc A -> Filter B (parallel or serial dual-filter)");
    btnOscBToB_.setTooltip("Route Osc B -> Filter B (unlit = Osc B direct to outputs)");

    for (auto* b : { &btnOscAToA_, &btnOscAToB_, &btnOscBToB_ })
    {
        b->getProperties().set("routeSquare", true);
        b->setWantsKeyboardFocus(false);
        addAndMakeVisible(b);
    }

    attAToA_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeOscAToA, btnOscAToA_);
    attAToB_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeOscAToB, btnOscAToB_);
    attBToB_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeOscBToB, btnOscBToB_);
}

RoutingDiagramPanel::~RoutingDiagramPanel()
{
    for (const char* id : { params::routeOscAToA, params::routeOscAToB, params::routeOscBToB })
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
    const int cx = getWidth() / 2;
    const int h = getHeight();
    const int oscATopMid = h / 4;          // Center of Osc A row (top half)
    const int oscBMid    = (h * 3) / 4;    // Center of Osc B row (bottom half)
    const int splitY     = oscBMid - 32;   // Upper entry into Filter B

    btnOscAToA_.setBounds(cx - 8, oscATopMid - 8, 16, 16);
    btnOscAToB_.setBounds(cx - 8, splitY - 8, 16, 16);
    btnOscBToB_.setBounds(cx - 8, oscBMid + 14, 16, 16);
}

void RoutingDiagramPanel::paint(juce::Graphics& g)
{
    const float cx = static_cast<float>(getWidth()) * 0.5f;
    const float w  = static_cast<float>(getWidth());
    const bool aToA = getParamBool(params::routeOscAToA);
    const bool aToB = getParamBool(params::routeOscAToB);
    const bool bToB = getParamBool(params::routeOscBToB);

    const float yOscA = static_cast<float>(btnOscAToA_.getBounds().getCentreY());
    const float yAToB = static_cast<float>(btnOscAToB_.getBounds().getCentreY());
    const float yOscB = static_cast<float>(btnOscBToB_.getBounds().getCentreY());

    auto drawPipe = [&](float x1, float y1, float x2, float y2, bool lit)
    {
        g.setColour(lit ? Palette::stripGreenDark : Palette::borderDark.withAlpha(0.60f));
        g.drawLine(x1, y1, x2, y2, lit ? 3.2f : 2.0f);
        g.setColour(lit ? Palette::stripGreen.brighter(0.25f) : Palette::borderLight.withAlpha(0.20f));
        g.drawLine(x1, y1 - 0.8f, x2, y2 - 0.8f, 1.0f);
    };

    drawPipe(0.0f, yOscA, w, yOscA, aToA);
    drawPipe(2.0f, yOscA, cx, yAToB - 4.0f, aToB);
    drawPipe(cx, yAToB, w, yAToB, aToB);
    drawPipe(0.0f, yOscB, w, yOscB, bToB);
}

// ==============================================================================
// FilterBridgeBar (Upward Filter B -> Shaper series arrow)
// ==============================================================================
FilterBridgeBar::FilterBridgeBar(juce::AudioProcessorValueTreeState& apvts)
    : apvts_(apvts)
{
    apvts_.addParameterListener(params::routeFilterBToA, this);
    btnFltBToA_.setTooltip("Route Filter B output -> Shaper / Filter A in series");
    btnFltBToA_.getProperties().set("routeSquare", true);
    btnFltBToA_.setWantsKeyboardFocus(false);
    addAndMakeVisible(btnFltBToA_);
    attFBToA_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::routeFilterBToA, btnFltBToA_);
}

FilterBridgeBar::~FilterBridgeBar()
{
    apvts_.removeParameterListener(params::routeFilterBToA, this);
}

void FilterBridgeBar::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<FilterBridgeBar>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void FilterBridgeBar::resized()
{
    const int btnX = std::min(getWidth() - 24, 96);
    btnFltBToA_.setBounds(btnX - 7, getHeight() - 15, 14, 14);
}

void FilterBridgeBar::paint(juce::Graphics& g)
{
    const float cy = static_cast<float>(getHeight()) * 0.5f;
    g.setColour(Palette::borderDark);
    g.drawHorizontalLine(static_cast<int>(cy), 0.0f, static_cast<float>(getWidth()));

    const float bx = static_cast<float>(btnFltBToA_.getBounds().getCentreX());
    juce::Path arrowTab;
    arrowTab.startNewSubPath(bx - 13.0f, static_cast<float>(getHeight()));
    arrowTab.lineTo(bx - 13.0f, 8.0f);
    arrowTab.lineTo(bx, 0.5f);
    arrowTab.lineTo(bx + 13.0f, 8.0f);
    arrowTab.lineTo(bx + 13.0f, static_cast<float>(getHeight()));
    arrowTab.closeSubPath();

    g.setColour(Palette::stripGreen);
    g.fillPath(arrowTab);
    g.setColour(Palette::labelDark);
    g.strokePath(arrowTab, juce::PathStrokeType(1.0f));
}

// ==============================================================================
// PresetBar (Moss Header + Gothic Malström Logo + LCD + Compact Step/Folder/Save + Keys)
// ==============================================================================
PresetBar::PresetBar(GraintableSynthProcessor& processor,
                     std::function<void(bool)> onToggleKeyboard)
    : processor_(processor),
      onToggleKeyboard_(std::move(onToggleKeyboard))
{
    for (auto* btn : { &prevBtn_, &nextBtn_, &presetMenuBtn_, &initBtn_, &loadBtn_, &saveBtn_ })
    {
        btn->setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
    }

    keysBtn_.setWantsKeyboardFocus(false);
    keysBtn_.getProperties().set("hardwareSmall", true);
    keysBtn_.getProperties().set("lightText", true);
    keysBtn_.setTooltip("Show / Hide On-Screen Piano Keyboard Drawer (PC QWERTY works anytime)");
    keysBtn_.onClick = [this]()
    {
        if (onToggleKeyboard_)
            onToggleKeyboard_(keysBtn_.getToggleState());
    };
    addAndMakeVisible(keysBtn_);

    presetMenuBtn_.getProperties().set("lcdButton", true);
    loadBtn_.getProperties().set("iconFolder", true);
    saveBtn_.getProperties().set("iconSave", true);

    prevBtn_.setTooltip("Previous Preset");
    nextBtn_.setTooltip("Next Preset");
    presetMenuBtn_.setTooltip("Browse Factory & User Presets by category");
    initBtn_.setTooltip("Reset patch to Init Graintable");
    loadBtn_.setTooltip("Load a .gtpreset JSON file from disk");
    saveBtn_.setTooltip("Save current patch as .gtpreset JSON file");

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

void PresetBar::setKeyboardToggleState(bool visible)
{
    keysBtn_.setToggleState(visible, juce::dontSendNotification);
}

void PresetBar::refreshDisplay()
{
    const auto& pm = processor_.getPresetManager();
    presetMenuBtn_.setButtonText(pm.getCurrentPresetName());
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
    auto area = getLocalBounds().reduced(10, 6);

    // Compact INIT + KEYS controls at top-right of moss header
    auto topStrip = area.removeFromTop(68);
    auto rightUtil = topStrip.removeFromRight(42);
    keysBtn_.setBounds(rightUtil.removeFromTop(27).reduced(2, 0));
    rightUtil.removeFromTop(4);
    initBtn_.setBounds(rightUtil.removeFromTop(18).reduced(2, 0));

    area.removeFromTop(8);
    auto patchRow = area.removeFromTop(26);
    saveBtn_.setBounds(patchRow.removeFromRight(24).reduced(1));
    loadBtn_.setBounds(patchRow.removeFromRight(24).reduced(1));
    auto stepCol = patchRow.removeFromRight(22).reduced(1, 0);
    const int halfH = stepCol.getHeight() / 2;
    prevBtn_.setBounds(stepCol.removeFromTop(halfH).reduced(0, 1));
    nextBtn_.setBounds(stepCol.reduced(0, 1));
    patchRow.removeFromRight(4);
    presetMenuBtn_.setBounds(patchRow.reduced(1, 1));
}

void PresetBar::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    fillTexturedPlate(g, b, Palette::headerGreenTop, Palette::headerGreenBot, 0.045f, 0x9123a4u);
    drawBevelGroove(g, b, false);

    // Bespoke Gothic Malström brand mark + subtitle
    const auto logoZone = juce::Rectangle<float>(12.0f, 6.0f, static_cast<float>(getWidth()) - 64.0f, 48.0f);
    drawGothicMalstromLogo(g, logoZone);

    g.setColour(Palette::labelLight.withAlpha(0.92f));
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText("G R A I N T A B L E   S Y N T H E S I Z E R",
               12, 54, getWidth() - 64, 14, juce::Justification::centred);
}

} // namespace graintable::ui
