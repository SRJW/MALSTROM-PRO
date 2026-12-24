#pragma once

#include "PluginProcessor/GraintableSynthProcessor.h"
#include "UI/MalstromLookAndFeel.h"
#include "UI/MalstromWidgets.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace graintable
{

class GraintableSynthEditor final : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    static constexpr int kBaseWidth = 1188;
    static constexpr int kBaseHeight = 440;
    static constexpr int kExpandedHeight = 504;

    explicit GraintableSynthEditor(GraintableSynthProcessor& processor);
    ~GraintableSynthEditor() override;

    void setKeyboardVisible(bool visible);
    [[nodiscard]] bool isKeyboardVisible() const noexcept { return keyboardVisible_; }

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;

private:
    class ContentRoot final : public juce::Component
    {
    public:
        explicit ContentRoot(GraintableSynthProcessor& proc,
                             std::function<void(bool)> onToggleKeyboard);
        void paint(juce::Graphics& g) override;
        void resized() override;
        void timerUpdate(const TelemetrySnapshot& snap);
        void setKeyboardVisible(bool visible);

    private:
        void rebuildBackgroundCache();
        void layoutOscillatorSection(juce::Rectangle<int> bounds, bool isOscB);
        void layoutModulatorSection(juce::Rectangle<int> bounds, bool isModB);
        void layoutPlayColumn(juce::Rectangle<int> bounds);
        void layoutProcessingAndOut(juce::Rectangle<int> bounds);
        void layoutFilterEnv(juce::Rectangle<int> bounds);
        void shiftQwertyOctave(int delta);
        friend class GraintableSynthEditor;

        GraintableSynthProcessor& processor_;
        juce::AudioProcessorValueTreeState& apvts_;
        bool keyboardVisible_ = false;

        ui::PresetBar presetBar_;

        // Play & MIDI Left Column
        std::unique_ptr<ui::NumericSpinnerDisplay> spinPoly_, spinPBRange_;
        std::unique_ptr<ui::LabeledKnob> kPorta_;
        juce::ToggleButton btnLegato_ { "legato" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attLegato_;
        ui::PitchModWheelControl pitchWheel_;
        ui::PitchModWheelControl modWheel_;
        std::uint32_t lastMidiSeen_ = 0;
        float noteOnGlow_ = 0.0f;
        float peakLeft_ = 0.0f;
        float peakRight_ = 0.0f;

        std::unique_ptr<ui::LabeledKnob> kVelLvlA_, kVelLvlB_, kVelFEnv_, kVelAtk_, kVelShift_, kVelMod_;
        ui::ThreeWayABSwitch swVelTarget_;

        std::unique_ptr<ui::LabeledKnob> kMWIndex_, kMWShift_, kMWFilter_, kMWMod_;
        ui::ThreeWayABSwitch swMWTarget_;

        // Osc A & Osc B
        juce::ToggleButton btnOscAOn_ { "" }, btnOscBOn_ { "" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attOscAOn_, attOscBOn_;
        ui::GraintableDisplay dispOscA_, dispOscB_;
        juce::Slider slIndexA_, slIndexB_;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attIndexA_, attIndexB_;
        std::unique_ptr<ui::LabeledKnob> kMotionA_, kShiftA_, kOctA_, kSemiA_, kCentA_;
        std::unique_ptr<ui::LabeledKnob> kMotionB_, kShiftB_, kOctB_, kSemiB_, kCentB_;
        std::unique_ptr<ui::LabeledVerticalSlider> slAtkA_, slDecA_, slSusA_, slRelA_, slVolA_;
        std::unique_ptr<ui::LabeledVerticalSlider> slAtkB_, slDecB_, slSusB_, slRelB_, slVolB_;

        // Mod A & Mod B
        juce::ToggleButton btnModAOn_ { "" }, btnModBOn_ { "" };
        juce::ToggleButton btnModAOneShot_ { "1-shot" }, btnModASync_ { "sync" };
        juce::ToggleButton btnModBOneShot_ { "1-shot" }, btnModBSync_ { "sync" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attModAOn_, attModASync_, attModAOneShot_;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attModBOn_, attModBSync_, attModBOneShot_;
        ui::ModCurveDisplay dispModA_, dispModB_;
        ui::ThreeWayABSwitch swModATarget_, swModBTarget_;
        std::unique_ptr<ui::LabeledKnob> kModARate_, kModAPitch_, kModAIndex_, kModAShift_;
        std::unique_ptr<ui::LabeledKnob> kModBRate_, kModBMotion_, kModBVol_, kModBFilter_, kModBModA_;

        // Shaper & Routing
        juce::ToggleButton btnShaperOn_ { "" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attShaperOn_;
        ui::ModeSelectorLEDGroup shaperModeLED_;
        std::unique_ptr<ui::LabeledKnob> kShaperAmt_;
        ui::RoutingDiagramPanel routingPanel_;
        ui::FilterBridgeBar filterBridge_;

        // Filter A, Filter Env, Filter B
        juce::ToggleButton btnFltAOn_ { "" }, btnFltAEnv_ { "env" }, btnFltAKbd_ { "kbd" };
        juce::ToggleButton btnFltBOn_ { "" }, btnFltBEnv_ { "env" }, btnFltBKbd_ { "kbd" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attFltAOn_, attFltAKbd_, attFltAEnv_;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attFltBOn_, attFltBKbd_, attFltBEnv_;
        ui::ModeSelectorLEDGroup fltAModeLED_, fltBModeLED_;
        std::unique_ptr<ui::LabeledKnob> kFltAFreq_, kFltARes_, kFltBFreq_, kFltBRes_;

        std::unique_ptr<ui::LabeledVerticalSlider> slFEnvAtk_, slFEnvDec_, slFEnvSus_, slFEnvRel_;
        juce::ToggleButton btnFEnvInv_ { "inv" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attFEnvInv_;
        std::unique_ptr<ui::LabeledKnob> kFEnvAmt_;

        // Output
        std::unique_ptr<ui::LabeledKnob> kMasterSpread_, kMasterVol_;

        // Collapsible Interactive On-Screen & QWERTY Keyboard strip
        juce::TextButton octDownBtn_ { "OCT -" };
        juce::TextButton octUpBtn_ { "OCT +" };
        int qwertyOctave_ = 4;
        juce::MidiKeyboardComponent keyboardComp_;

        // Stored panel & green-well bounds for cached textured rack painting
        juce::Rectangle<int> rectPlay_, rectPlayLeft_, rectVelBox_, rectMWBox_, rectVelPocket1_, rectMWPocket1_;
        juce::Rectangle<int> rectOscA_, rectOscB_, rectModA_, rectModB_;
        juce::Rectangle<int> rectOscAWells_, rectOscBWells_, rectModAWells_, rectModBWells_, rectFEnvWell_;
        juce::Rectangle<int> rectShaper_, rectPipe_, rectRoute_, rectBridge_, rectFltA_, rectFEnv_, rectFltB_, rectOut_, rectMeter_, rectKeys_;
        juce::Point<float> fltAResC_, fltAFreqC_, fltBResC_, fltBFreqC_;
        float fltAResR_ = 12.0f, fltAFreqR_ = 17.0f, fltBResR_ = 12.0f, fltBFreqR_ = 17.0f;

        juce::Image bgCache_;
        bool bgDirty_ = true;
    };

    void timerCallback() override;

    GraintableSynthProcessor& processor_;
    ui::MalstromLookAndFeel lookAndFeel_;
    ContentRoot contentRoot_;
    bool keyboardVisible_ = false;
    juce::TooltipWindow tooltipWindow_ { this, 450 };
    juce::ComponentBoundsConstrainer constrainer_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GraintableSynthEditor)
};

} // namespace graintable
