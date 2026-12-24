#pragma once

#include "PluginProcessor/GraintableSynthProcessor.h"
#include "UI/CustomComponents/CustomButton.h"
#include "UI/CustomComponents/CustomDisplay.h"
#include "UI/CustomComponents/CustomEnvelope.h"
#include "UI/CustomComponents/CustomKnob.h"
#include "UI/CustomComponents/CustomLED.h"
#include "UI/CustomComponents/CustomPanel.h"
#include "UI/CustomComponents/CustomSelector.h"
#include "UI/CustomComponents/CustomSlider.h"
#include "UI/GeometrySpec.h"
#include "UI/MalstromLookAndFeel.h"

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
    static constexpr int kBaseWidth = ui::spec::kDesignWidth;
    static constexpr int kBaseHeight = ui::spec::kDesignHeight;
    static constexpr int kExpandedHeight = ui::spec::kExpandedHeight;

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
        void shiftQwertyOctave(int delta);
        void stepPreset(int delta);
        void savePresetDialog();
        void loadPresetDialog();
        bool getParamBool(const char* id) const;
        friend class GraintableSynthEditor;

        GraintableSynthProcessor& processor_;
        juce::AudioProcessorValueTreeState& apvts_;
        std::function<void(bool)> onToggleKeyboard_;
        bool keyboardVisible_ = false;
        std::unique_ptr<juce::FileChooser> fileChooser_;

        // Header controls (exact 1400x520 Malström header)
        ui::CustomDisplay dispPreset_;
        ui::CustomButton btnPresetUp_   { ui::CustomButton::Style::ArrowUp, "", "Previous Preset" };
        ui::CustomButton btnPresetDown_ { ui::CustomButton::Style::ArrowDown, "", "Next Preset" };
        ui::CustomButton btnPresetLoad_ { ui::CustomButton::Style::IconFolder, "", "Load .gtpreset file" };
        ui::CustomButton btnPresetSave_ { ui::CustomButton::Style::IconSave, "", "Save .gtpreset file" };

        // Discreet collapsible keyboard button on right rack ear (keeps faceplate 100% pure reference)
        ui::CustomButton btnKeysToggle_ { ui::CustomButton::Style::SmallTopCapsule, "keys", "Show / Hide Piano Drawer (F1)" };

        // Left Play / Velocity / Mod Wheel
        std::unique_ptr<ui::CustomDisplay> dispPoly_, dispPBRange_;
        std::unique_ptr<ui::CustomKnob> kPorta_;
        ui::CustomSlider wheelPB_  { ui::CustomSlider::Style::PitchBendWheel, "", "Pitch Bend Wheel (springs to center)" };
        ui::CustomSlider wheelMod_ { ui::CustomSlider::Style::ModWheel, "", "Modulation Wheel (CC1)" };
        ui::CustomButton btnLegato_ { ui::CustomButton::Style::SideCapsule, "legato", "Legato glide mode" };
        ui::CustomLED ledNoteOn_ { ui::CustomLED::Style::RoundIndicator, "note on" };
        std::uint32_t lastMidiSeen_ = 0;
        float noteOnGlow_ = 0.0f;

        std::unique_ptr<ui::CustomKnob> kVelLvlA_, kVelLvlB_, kVelFEnv_, kVelAtk_, kVelShift_, kVelMod_;
        ui::CustomSelector selVelTarget_;
        std::unique_ptr<ui::CustomKnob> kMWIndex_, kMWShift_, kMWFilter_, kMWMod_;
        ui::CustomSelector selMWTarget_;

        // Mod A & Mod B
        ui::CustomButton btnModAOn_ { ui::CustomButton::Style::PowerSquare, "", "Enable/Disable Mod A" };
        ui::CustomButton btnModBOn_ { ui::CustomButton::Style::PowerSquare, "", "Enable/Disable Mod B" };
        ui::CustomDisplay dispModA_, dispModB_;
        ui::CustomButton btnModA1Shot_ { ui::CustomButton::Style::SmallTopCapsule, "1-shot", "Mod A One Shot" };
        ui::CustomButton btnModASync_  { ui::CustomButton::Style::SmallTopCapsule, "sync",   "Mod A Tempo Sync" };
        ui::CustomButton btnModB1Shot_ { ui::CustomButton::Style::SmallTopCapsule, "1-shot", "Mod B One Shot" };
        ui::CustomButton btnModBSync_  { ui::CustomButton::Style::SmallTopCapsule, "sync",   "Mod B Tempo Sync" };
        ui::CustomSelector selModATarget_, selModBTarget_;
        std::unique_ptr<ui::CustomKnob> kModARate_, kModAPitch_, kModAIndex_, kModAShift_;
        std::unique_ptr<ui::CustomKnob> kModBRate_, kModBMotion_, kModBVol_, kModBFilter_, kModBModA_;

        // Filter Env (Top Right, taller)
        ui::CustomEnvelope envFilterEnv_;
        ui::CustomButton btnFEnvInv_ { ui::CustomButton::Style::SmallTopCapsule, "inv", "Invert Filter Envelope" };
        std::unique_ptr<ui::CustomKnob> kFEnvAmt_;

        // Osc A & Osc B
        ui::CustomButton btnOscAOn_ { ui::CustomButton::Style::PowerSquare, "", "Enable/Disable Osc A" };
        ui::CustomButton btnOscBOn_ { ui::CustomButton::Style::PowerSquare, "", "Enable/Disable Osc B" };
        ui::CustomDisplay dispOscA_, dispOscB_;
        std::unique_ptr<ui::CustomKnob> kMotionA_, kShiftA_, kOctA_, kSemiA_, kCentA_;
        std::unique_ptr<ui::CustomKnob> kMotionB_, kShiftB_, kOctB_, kSemiB_, kCentB_;
        ui::CustomSlider slIndexA_ { ui::CustomSlider::Style::HorizontalIndex, "index", "Osc A Index (0-127)" };
        ui::CustomSlider slIndexB_ { ui::CustomSlider::Style::HorizontalIndex, "index", "Osc B Index (0-127)" };
        ui::CustomEnvelope envOscA_, envOscB_;
        ui::CustomSlider slVolA_ { ui::CustomSlider::Style::VerticalFader, "vol", "Osc A Output Level", false };
        ui::CustomSlider slVolB_ { ui::CustomSlider::Style::VerticalFader, "vol", "Osc B Output Level", false };

        // Routing & Shaper & Filters
        ui::CustomButton btnRouteAToA_  { ui::CustomButton::Style::RouteSquare, "", "Route Osc A -> Shaper / Filter A" };
        ui::CustomButton btnRouteAToB_  { ui::CustomButton::Style::RouteSquare, "", "Route Osc A -> Filter B" };
        ui::CustomButton btnRouteBToB_  { ui::CustomButton::Style::RouteSquare, "", "Route Osc B -> Filter B" };
        ui::CustomButton btnRouteFBToA_ { ui::CustomButton::Style::RouteSquare, "", "Route Filter B -> Shaper / Filter A" };

        ui::CustomButton btnShaperOn_ { ui::CustomButton::Style::PowerSquare, "", "Enable/Disable Shaper" };
        ui::CustomSelector selShaperMode_;
        std::unique_ptr<ui::CustomKnob> kShaperAmt_;

        ui::CustomButton btnFltAOn_  { ui::CustomButton::Style::PowerSquare, "", "Enable/Disable Filter A" };
        ui::CustomButton btnFltAEnv_ { ui::CustomButton::Style::SmallTopCapsule, "env", "Filter A Envelope" };
        ui::CustomButton btnFltAKbd_ { ui::CustomButton::Style::SmallTopCapsule, "kbd", "Filter A Keyboard Tracking" };
        ui::CustomSelector selFltAMode_;
        std::unique_ptr<ui::CustomKnob> kFltARes_, kFltAFreq_;

        ui::CustomButton btnFltBOn_  { ui::CustomButton::Style::PowerSquare, "", "Enable/Disable Filter B" };
        ui::CustomButton btnFltBEnv_ { ui::CustomButton::Style::SmallTopCapsule, "env", "Filter B Envelope" };
        ui::CustomButton btnFltBKbd_ { ui::CustomButton::Style::SmallTopCapsule, "kbd", "Filter B Keyboard Tracking" };
        ui::CustomSelector selFltBMode_;
        std::unique_ptr<ui::CustomKnob> kFltBRes_, kFltBFreq_;

        // Output
        ui::CustomLED ledMeter_ { ui::CustomLED::Style::StereoMeter };
        std::unique_ptr<ui::CustomKnob> kMasterSpread_, kMasterVol_;

        // Optional collapsible keyboard drawer (hidden in 1400x520 base view)
        juce::TextButton octDownBtn_ { "OCT -" };
        juce::TextButton octUpBtn_ { "OCT +" };
        int qwertyOctave_ = 4;
        juce::MidiKeyboardComponent keyboardComp_;
        juce::Rectangle<int> rectKeys_;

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
