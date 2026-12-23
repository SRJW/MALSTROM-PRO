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
    static constexpr int kBaseWidth = 1200;
    static constexpr int kBaseHeight = 740;

    explicit GraintableSynthEditor(GraintableSynthProcessor& processor);
    ~GraintableSynthEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    class ContentRoot final : public juce::Component
    {
    public:
        explicit ContentRoot(GraintableSynthProcessor& proc);
        void paint(juce::Graphics& g) override;
        void resized() override;
        void timerUpdate(const TelemetrySnapshot& snap);

    private:
        void layoutOscillatorSection(juce::Rectangle<int> bounds, bool isOscB);
        void layoutModulatorSection(juce::Rectangle<int> bounds, bool isModB);
        void layoutPlayColumn(juce::Rectangle<int> bounds);
        void layoutBottomSection(juce::Rectangle<int> bounds);
        void shiftQwertyOctave(int delta);
        friend class GraintableSynthEditor;

        GraintableSynthProcessor& processor_;
        juce::AudioProcessorValueTreeState& apvts_;

        ui::PresetBar presetBar_;

        // Play & MIDI Left Column
        std::unique_ptr<ui::NumericSpinnerDisplay> spinPoly_, spinPBRange_;
        std::unique_ptr<ui::LabeledKnob> kPorta_;
        juce::ToggleButton btnLegato_ { "LEGATO" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attLegato_;
        ui::PitchModWheelControl pitchWheel_;
        ui::PitchModWheelControl modWheel_;

        std::unique_ptr<ui::LabeledKnob> kVelLvlA_, kVelLvlB_, kVelFEnv_, kVelAtk_, kVelShift_, kVelMod_;
        ui::ThreeWayABSwitch swVelTarget_;

        std::unique_ptr<ui::LabeledKnob> kMWIndex_, kMWShift_, kMWFilter_, kMWMod_;
        ui::ThreeWayABSwitch swMWTarget_;

        // Osc A & Osc B
        juce::ToggleButton btnOscAOn_ { "OSC A" }, btnOscBOn_ { "OSC B" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attOscAOn_, attOscBOn_;
        ui::GraintableDisplay dispOscA_, dispOscB_;
        juce::Slider slIndexA_, slIndexB_;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attIndexA_, attIndexB_;
        std::unique_ptr<ui::LabeledKnob> kMotionA_, kShiftA_, kOctA_, kSemiA_, kCentA_, kVolA_;
        std::unique_ptr<ui::LabeledKnob> kMotionB_, kShiftB_, kOctB_, kSemiB_, kCentB_, kVolB_;
        std::unique_ptr<ui::LabeledVerticalSlider> slAtkA_, slDecA_, slSusA_, slRelA_;
        std::unique_ptr<ui::LabeledVerticalSlider> slAtkB_, slDecB_, slSusB_, slRelB_;

        // Mod A & Mod B
        juce::ToggleButton btnModAOn_ { "MOD A" }, btnModBOn_ { "MOD B" };
        juce::ToggleButton btnModASync_ { "SYNC" }, btnModAOneShot_ { "1-SHOT" };
        juce::ToggleButton btnModBSync_ { "SYNC" }, btnModBOneShot_ { "1-SHOT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attModAOn_, attModASync_, attModAOneShot_;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attModBOn_, attModBSync_, attModBOneShot_;
        ui::ModCurveDisplay dispModA_, dispModB_;
        ui::ThreeWayABSwitch swModATarget_, swModBTarget_;
        std::unique_ptr<ui::LabeledKnob> kModARate_, kModAPitch_, kModAIndex_, kModAShift_;
        std::unique_ptr<ui::LabeledKnob> kModBRate_, kModBMotion_, kModBVol_, kModBFilter_, kModBModA_;

        // Shaper & Routing
        juce::ToggleButton btnShaperOn_ { "ON" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attShaperOn_;
        ui::ModeSelectorLEDGroup shaperModeLED_;
        std::unique_ptr<ui::LabeledKnob> kShaperAmt_;
        ui::RoutingDiagramPanel routingPanel_;

        // Filter A, Filter Env, Filter B
        juce::ToggleButton btnFltAOn_ { "ON" }, btnFltAKbd_ { "KBD" }, btnFltAEnv_ { "ENV" };
        juce::ToggleButton btnFltBOn_ { "ON" }, btnFltBKbd_ { "KBD" }, btnFltBEnv_ { "ENV" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attFltAOn_, attFltAKbd_, attFltAEnv_;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attFltBOn_, attFltBKbd_, attFltBEnv_;
        ui::ModeSelectorLEDGroup fltAModeLED_, fltBModeLED_;
        std::unique_ptr<ui::LabeledKnob> kFltAFreq_, kFltARes_, kFltBFreq_, kFltBRes_;

        std::unique_ptr<ui::LabeledVerticalSlider> slFEnvAtk_, slFEnvDec_, slFEnvSus_, slFEnvRel_;
        juce::ToggleButton btnFEnvInv_ { "INV" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attFEnvInv_;
        std::unique_ptr<ui::LabeledKnob> kFEnvAmt_;

        // Output
        std::unique_ptr<ui::LabeledKnob> kMasterVol_, kMasterSpread_;

        // Interactive On-Screen & QWERTY Keyboard strip
        juce::TextButton octDownBtn_ { "OCT -" };
        juce::TextButton octUpBtn_ { "OCT +" };
        int qwertyOctave_ = 4; // C4 = Middle C (60)
        juce::MidiKeyboardComponent keyboardComp_;

        // Stored panel bounds for clean framed painting
        juce::Rectangle<int> rectPlay_, rectVelBox_, rectMWBox_, rectOscA_, rectOscB_, rectModA_, rectModB_;
        juce::Rectangle<int> rectShaper_, rectRoute_, rectFltA_, rectFEnv_, rectFltB_, rectOut_, rectKeys_;
    };

    void timerCallback() override;

    GraintableSynthProcessor& processor_;
    ui::MalstromLookAndFeel lookAndFeel_;
    ContentRoot contentRoot_;
    juce::TooltipWindow tooltipWindow_ { this, 450 };
    juce::ComponentBoundsConstrainer constrainer_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GraintableSynthEditor)
};

} // namespace graintable
