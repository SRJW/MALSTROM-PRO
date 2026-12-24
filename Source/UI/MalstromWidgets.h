#pragma once

#include "DSP/GraintableEngine/GraintableLibrary.h"
#include "DSP/Modulators/Modulator.h"
#include "PluginProcessor/GraintableSynthProcessor.h"
#include "UI/MalstromLookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace graintable::ui
{

class LabeledKnob final : public juce::Component
{
public:
    LabeledKnob(juce::AudioProcessorValueTreeState& apvts,
                const char* paramId,
                const juce::String& labelText,
                const juce::String& tooltipText,
                bool bipolar = false,
                int knobColorTag = 0);

    void resized() override;
    [[nodiscard]] juce::Slider& getSlider() noexcept { return slider_; }

private:
    juce::Slider slider_;
    juce::Label label_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;
};

class LabeledVerticalSlider final : public juce::Component
{
public:
    LabeledVerticalSlider(juce::AudioProcessorValueTreeState& apvts,
                          const char* paramId,
                          const juce::String& shortLabel,
                          const juce::String& tooltipText,
                          bool inGreenWell = false);

    void resized() override;

private:
    juce::Slider slider_;
    juce::Label label_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;
};

class NumericSpinnerDisplay final : public juce::Component,
                                    public juce::SettableTooltipClient,
                                    private juce::AudioProcessorValueTreeState::Listener
{
public:
    NumericSpinnerDisplay(juce::AudioProcessorValueTreeState& apvts,
                          const char* paramId,
                          const juce::String& labelText,
                          int minVal,
                          int maxVal,
                          const juce::String& tooltipText);
    ~NumericSpinnerDisplay() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void stepValue(int delta);

    juce::AudioProcessorValueTreeState& apvts_;
    juce::String paramId_;
    juce::String labelText_;
    int minVal_;
    int maxVal_;
    juce::TextButton upBtn_ { "^" };
    juce::TextButton downBtn_ { "v" };
};

class GraintableDisplay final : public juce::Component,
                                public juce::SettableTooltipClient,
                                private juce::AudioProcessorValueTreeState::Listener
{
public:
    GraintableDisplay(juce::AudioProcessorValueTreeState& apvts,
                      const dsp::GraintableLibrary& library,
                      const char* tableParamId,
                      const char* indexParamId);
    ~GraintableDisplay() override;

    void setLiveGrainPosition(float pos) noexcept;
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void stepTable(int delta);
    void showCategoryMenu();

    juce::AudioProcessorValueTreeState& apvts_;
    const dsp::GraintableLibrary& library_;
    juce::String tableParamId_;
    juce::String indexParamId_;

    juce::TextButton prevBtn_ { "^" };
    juce::TextButton nextBtn_ { "v" };
    float liveGrainPos_ = -1.0f;
};

class ModCurveDisplay final : public juce::Component,
                              public juce::SettableTooltipClient,
                              private juce::AudioProcessorValueTreeState::Listener
{
public:
    ModCurveDisplay(juce::AudioProcessorValueTreeState& apvts,
                    const char* curveParamId);
    ~ModCurveDisplay() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void stepCurve(int delta);
    void showCurveMenu();

    juce::AudioProcessorValueTreeState& apvts_;
    juce::String curveParamId_;
    juce::TextButton prevBtn_ { "^" };
    juce::TextButton nextBtn_ { "v" };
};

class ModeSelectorLEDGroup final : public juce::Component,
                                  public juce::SettableTooltipClient,
                                  private juce::AudioProcessorValueTreeState::Listener
{
public:
    ModeSelectorLEDGroup(juce::AudioProcessorValueTreeState& apvts,
                         const char* paramId,
                         const juce::StringArray& modeNames,
                         const juce::String& tooltipText);
    ~ModeSelectorLEDGroup() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void setModeIndex(int idx);
    int getModeIndex() const;

    juce::AudioProcessorValueTreeState& apvts_;
    juce::String paramId_;
    juce::StringArray modeNames_;
    juce::TextButton cycleBtn_ { "mode" };
    std::vector<juce::Rectangle<int>> itemRects_;
};

class ThreeWayABSwitch final : public juce::Component,
                               public juce::SettableTooltipClient,
                               private juce::AudioProcessorValueTreeState::Listener
{
public:
    ThreeWayABSwitch(juce::AudioProcessorValueTreeState& apvts,
                     const char* paramId,
                     const juce::String& tooltipText);
    ~ThreeWayABSwitch() override;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    int getSelection() const;
    void setSelection(int idx);

    juce::AudioProcessorValueTreeState& apvts_;
    juce::String paramId_;
};

class PitchModWheelControl final : public juce::Component,
                                   public juce::SettableTooltipClient
{
public:
    PitchModWheelControl(bool isPitchBend, std::function<void(float)> onChange);

    void setExternalValue(float value) noexcept;
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void updateFromY(float y);

    bool isPitchBend_;
    std::function<void(float)> onChange_;
    float value_ = 0.0f; // -1..+1 for PitchBend, 0..1 for ModWheel
    bool isDragging_ = false;
};

class RoutingDiagramPanel final : public juce::Component,
                                  private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit RoutingDiagramPanel(juce::AudioProcessorValueTreeState& apvts);
    ~RoutingDiagramPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    bool getParamBool(const char* id) const;

    juce::AudioProcessorValueTreeState& apvts_;
    juce::ToggleButton btnOscAToA_ { "" };
    juce::ToggleButton btnOscAToB_ { "" };
    juce::ToggleButton btnOscBToB_ { "" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attAToA_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attAToB_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attBToB_;
};

class FilterBridgeBar final : public juce::Component,
                              private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit FilterBridgeBar(juce::AudioProcessorValueTreeState& apvts);
    ~FilterBridgeBar() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    juce::AudioProcessorValueTreeState& apvts_;
    juce::ToggleButton btnFltBToA_ { "" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attFBToA_;
};

class PresetBar final : public juce::Component
{
public:
    PresetBar(GraintableSynthProcessor& processor,
              std::function<void(bool)> onToggleKeyboard);

    void setKeyboardToggleState(bool visible);
    void refreshDisplay();
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void showPresetMenu();
    void savePresetDialog();
    void loadPresetDialog();

    GraintableSynthProcessor& processor_;
    std::function<void(bool)> onToggleKeyboard_;
    juce::TextButton prevBtn_ { "^" };
    juce::TextButton nextBtn_ { "v" };
    juce::TextButton presetMenuBtn_ { "Init Graintable" };
    juce::TextButton initBtn_ { "INIT" };
    juce::TextButton loadBtn_ { "" };
    juce::TextButton saveBtn_ { "" };
    juce::ToggleButton keysBtn_ { "keys" };

    std::unique_ptr<juce::FileChooser> fileChooser_;
};

} // namespace graintable::ui
