#include "UI/CustomComponents/CustomSelector.h"

#include <algorithm>
#include <cmath>

namespace graintable::ui
{

CustomSelector::CustomSelector(juce::AudioProcessorValueTreeState& apvts,
                               const char* paramId,
                               const juce::String& tooltipText)
    : style_(Style::ThreeWayAB),
      apvts_(apvts),
      paramId_(paramId)
{
    apvts_.addParameterListener(paramId_, this);
    setTooltip(tooltipText);
}

CustomSelector::CustomSelector(juce::AudioProcessorValueTreeState& apvts,
                               const char* paramId,
                               const juce::StringArray& modeNames,
                               const juce::String& tooltipText)
    : style_(Style::LEDModeList),
      apvts_(apvts),
      paramId_(paramId),
      modeNames_(modeNames)
{
    apvts_.addParameterListener(paramId_, this);
    setTooltip(tooltipText);

    cycleBtn_.setTooltip(tooltipText + " (Click mode button or label)");
    cycleBtn_.setOnClick([this]()
    {
        if (modeNames_.size() > 0)
            setIndex((getIndex() + 1) % modeNames_.size());
    });
    addAndMakeVisible(cycleBtn_);
}

CustomSelector::~CustomSelector()
{
    apvts_.removeParameterListener(paramId_, this);
}

void CustomSelector::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<CustomSelector>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

int CustomSelector::getIndex() const
{
    const int maxIdx = (style_ == Style::ThreeWayAB) ? 2 : std::max(0, modeNames_.size() - 1);
    if (const auto* raw = apvts_.getRawParameterValue(paramId_))
        return std::clamp(static_cast<int>(std::lround(raw->load())), 0, maxIdx);
    return (style_ == Style::ThreeWayAB) ? 1 : 0;
}

void CustomSelector::setIndex(int idx)
{
    const int maxIdx = (style_ == Style::ThreeWayAB) ? 2 : std::max(0, modeNames_.size() - 1);
    if (auto* param = apvts_.getParameter(paramId_))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(std::clamp(idx, 0, maxIdx))));
}

void CustomSelector::resized()
{
    if (style_ != Style::LEDModeList)
        return;

    auto area = getLocalBounds();
    cycleBtn_.setBounds(area.removeFromBottom(28).withWidth(std::min(area.getWidth(), 40)));
    area.removeFromBottom(2);

    itemRects_.clear();
    if (modeNames_.isEmpty())
        return;

    const int rowH = std::max(12, std::min(16, area.getHeight() / modeNames_.size()));
    for (int i = 0; i < modeNames_.size(); ++i)
        itemRects_.push_back(area.removeFromTop(rowH));
}

void CustomSelector::mouseUp(const juce::MouseEvent& e)
{
    if (style_ == Style::ThreeWayAB)
    {
        const float relY = static_cast<float>(e.y) / static_cast<float>(std::max(1, getHeight()));
        if (relY < 0.33f)      setIndex(0);
        else if (relY < 0.67f) setIndex(1);
        else                   setIndex(2);
        return;
    }

    for (std::size_t i = 0; i < itemRects_.size(); ++i)
    {
        if (itemRects_[i].contains(e.getPosition()))
        {
            setIndex(static_cast<int>(i));
            return;
        }
    }
}

void CustomSelector::paint(juce::Graphics& g)
{
    if (style_ == Style::ThreeWayAB)
    {
        const auto raw = getLocalBounds().toFloat().reduced(1.0f);
        const auto b = raw.withSizeKeepingCentre(std::min(raw.getWidth(), 24.0f), std::min(raw.getHeight(), 44.0f));
        const int sel = getIndex();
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
        return;
    }

    const int activeIdx = getIndex();
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));

    for (int i = 0; i < static_cast<int>(itemRects_.size()); ++i)
    {
        const bool isActive = (i == activeIdx);
        const auto r = itemRects_[static_cast<std::size_t>(i)];

        const float dotX = static_cast<float>(r.getX() + 5);
        const float dotY = static_cast<float>(r.getCentreY());
        g.setColour(Palette::labelDark);
        g.fillEllipse(dotX - 3.4f, dotY - 3.4f, 6.8f, 6.8f);
        g.setColour(isActive ? Palette::amberBright : Palette::amberDim);
        g.fillEllipse(dotX - 2.3f, dotY - 2.3f, 4.6f, 4.6f);

        g.setColour(Palette::labelDark);
        g.drawFittedText(modeNames_[i], r.withTrimmedLeft(11), juce::Justification::centredLeft, 1, 0.78f);
    }
}

} // namespace graintable::ui
