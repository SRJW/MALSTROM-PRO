#pragma once

#include "UI/CustomComponents/CustomPanel.h"
#include "UI/CustomComponents/CustomSlider.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

class CustomEnvelope final : public juce::Component
{
public:
    CustomEnvelope(juce::AudioProcessorValueTreeState& apvts,
                   const char* atkParamId,
                   const char* decParamId,
                   const char* susParamId,
                   const char* relParamId,
                   const juce::String& sectionName);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    CustomSlider atk_, dec_, sus_, rel_;
};

} // namespace graintable::ui
