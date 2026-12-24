#pragma once

#include "DSP/GraintableEngine/GraintableLibrary.h"
#include "DSP/Modulators/Modulator.h"
#include "PluginProcessor/GraintableSynthProcessor.h"
#include "UI/CustomComponents/CustomButton.h"
#include "UI/CustomComponents/CustomPanel.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

class CustomDisplay final : public juce::Component,
                            public juce::SettableTooltipClient,
                            private juce::AudioProcessorValueTreeState::Listener
{
public:
    enum class Style
    {
        NumericSpinner, // Polyphony / Pitch Bend Range
        OscWaveLCD,     // Single-line scanlined Graintable selector + ▲▼
        ModCurveCRT,    // Square green-well CRT wave preview + ▲▼
        PresetLCD       // Clickable preset bar LCD
    };

    // NumericSpinner / ModCurveCRT constructor
    CustomDisplay(Style style,
                  juce::AudioProcessorValueTreeState& apvts,
                  const char* paramId,
                  const juce::String& labelText = "",
                  int minVal = 0,
                  int maxVal = 0,
                  const juce::String& tooltipText = "");

    // OscWaveLCD constructor
    CustomDisplay(juce::AudioProcessorValueTreeState& apvts,
                  const dsp::GraintableLibrary& library,
                  const char* tableParamId,
                  const char* indexParamId);

    // PresetLCD constructor
    explicit CustomDisplay(GraintableSynthProcessor& processor);

    ~CustomDisplay() override;

    void setLiveGrainPosition(float pos) noexcept;
    void refreshPreset();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void stepNumericOrEnum(int delta);
    void showMenu();

    Style style_;
    GraintableSynthProcessor* processor_ = nullptr;
    juce::AudioProcessorValueTreeState* apvts_ = nullptr;
    const dsp::GraintableLibrary* library_ = nullptr;
    juce::String paramId_;
    juce::String secondaryParamId_;
    juce::String labelText_;
    int minVal_ = 0;
    int maxVal_ = 0;
    float liveGrainPos_ = -1.0f;

    CustomButton upBtn_ { CustomButton::Style::ArrowUp };
    CustomButton downBtn_ { CustomButton::Style::ArrowDown };
};

} // namespace graintable::ui
