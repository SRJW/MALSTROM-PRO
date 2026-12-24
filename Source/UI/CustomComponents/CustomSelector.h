#pragma once

#include "UI/CustomComponents/CustomButton.h"
#include "UI/MalstromLookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace graintable::ui
{

class CustomSelector final : public juce::Component,
                             public juce::SettableTooltipClient,
                             private juce::AudioProcessorValueTreeState::Listener
{
public:
    enum class Style
    {
        ThreeWayAB,  // Vertical A / - / B rocker switch
        LEDModeList  // Tight list of round amber LEDs + bottom "mode" CustomButton
    };

    // ThreeWayAB constructor
    CustomSelector(juce::AudioProcessorValueTreeState& apvts,
                   const char* paramId,
                   const juce::String& tooltipText);

    // LEDModeList constructor
    CustomSelector(juce::AudioProcessorValueTreeState& apvts,
                   const char* paramId,
                   const juce::StringArray& modeNames,
                   const juce::String& tooltipText);

    ~CustomSelector() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    int getIndex() const;
    void setIndex(int idx);

    Style style_;
    juce::AudioProcessorValueTreeState& apvts_;
    juce::String paramId_;
    juce::StringArray modeNames_;
    CustomButton cycleBtn_ { CustomButton::Style::ModeSlit, "mode" };
    std::vector<juce::Rectangle<int>> itemRects_;
};

} // namespace graintable::ui
