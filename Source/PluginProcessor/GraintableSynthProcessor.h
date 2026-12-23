#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/VoiceManager/VoiceManager.h"
#include "Presets/PresetManager.h"

namespace graintable
{

struct TelemetrySnapshot
{
    int activeVoices = 0;
    float peakLeft = 0.0f;
    float peakRight = 0.0f;
    float pitchBendNorm = 0.0f;
    float modWheelNorm = 0.0f;
    float oscAGrainPos = 0.0f;
    float oscBGrainPos = 0.0f;
    std::uint64_t midiNoteOnCount = 0;
};

class GraintableSynthProcessor final : public juce::AudioProcessor
{
public:
    GraintableSynthProcessor();
    ~GraintableSynthProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

#ifdef JucePlugin_Name
    const juce::String getName() const override { return JucePlugin_Name; }
#else
    const juce::String getName() const override { return "Graintable Synthesizer"; }
#endif
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Init"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    [[nodiscard]] juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts_; }
    [[nodiscard]] const dsp::VoiceManager& getVoiceManager() const noexcept { return voiceManager_; }
    [[nodiscard]] presets::PresetManager& getPresetManager() noexcept { return presetManager_; }
    [[nodiscard]] juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState_; }

    // Bidirectional UI Pitch Bend / Mod Wheel & lock-free telemetry
    void setPitchBendFromUI(float normMinus1to1) noexcept;
    void setModWheelFromUI(float norm0to1) noexcept;
    [[nodiscard]] TelemetrySnapshot getTelemetry() const noexcept;

    // Allows deterministic testing of tempo sync without an external DAW playhead
    void setFallbackTempoInfo(dsp::HostTempoInfo info) noexcept { fallbackTempo_ = info; }

private:
    dsp::SynthEngineParams readParamsSnapshot() const noexcept;
    dsp::HostTempoInfo queryHostTempoInfo() const noexcept;

    dsp::VoiceManager voiceManager_;
    juce::AudioProcessorValueTreeState apvts_;
    presets::PresetManager presetManager_;
    juce::MidiKeyboardState keyboardState_;

    // Osc A
    std::atomic<float>* pOscAOn_ = nullptr;
    std::atomic<float>* pOscATable_ = nullptr;
    std::atomic<float>* pOscAIndex_ = nullptr;
    std::atomic<float>* pOscAMotion_ = nullptr;
    std::atomic<float>* pOscAShift_ = nullptr;
    std::atomic<float>* pOscAOct_ = nullptr;
    std::atomic<float>* pOscASemi_ = nullptr;
    std::atomic<float>* pOscACent_ = nullptr;
    std::atomic<float>* pOscAVol_ = nullptr;
    std::atomic<float>* pOscAAtk_ = nullptr;
    std::atomic<float>* pOscADec_ = nullptr;
    std::atomic<float>* pOscASus_ = nullptr;
    std::atomic<float>* pOscARel_ = nullptr;

    // Osc B
    std::atomic<float>* pOscBOn_ = nullptr;
    std::atomic<float>* pOscBTable_ = nullptr;
    std::atomic<float>* pOscBIndex_ = nullptr;
    std::atomic<float>* pOscBMotion_ = nullptr;
    std::atomic<float>* pOscBShift_ = nullptr;
    std::atomic<float>* pOscBOct_ = nullptr;
    std::atomic<float>* pOscBSemi_ = nullptr;
    std::atomic<float>* pOscBCent_ = nullptr;
    std::atomic<float>* pOscBVol_ = nullptr;
    std::atomic<float>* pOscBAtk_ = nullptr;
    std::atomic<float>* pOscBDec_ = nullptr;
    std::atomic<float>* pOscBSus_ = nullptr;
    std::atomic<float>* pOscBRel_ = nullptr;

    // Mod A & Mod B
    std::atomic<float>* pModAOn_ = nullptr;
    std::atomic<float>* pModACurve_ = nullptr;
    std::atomic<float>* pModARate_ = nullptr;
    std::atomic<float>* pModASync_ = nullptr;
    std::atomic<float>* pModAOneShot_ = nullptr;
    std::atomic<float>* pModATarget_ = nullptr;
    std::atomic<float>* pModAPitch_ = nullptr;
    std::atomic<float>* pModAIndex_ = nullptr;
    std::atomic<float>* pModAShift_ = nullptr;

    std::atomic<float>* pModBOn_ = nullptr;
    std::atomic<float>* pModBCurve_ = nullptr;
    std::atomic<float>* pModBRate_ = nullptr;
    std::atomic<float>* pModBSync_ = nullptr;
    std::atomic<float>* pModBOneShot_ = nullptr;
    std::atomic<float>* pModBTarget_ = nullptr;
    std::atomic<float>* pModBMotion_ = nullptr;
    std::atomic<float>* pModBVol_ = nullptr;
    std::atomic<float>* pModBFilter_ = nullptr;
    std::atomic<float>* pModBModA_ = nullptr;

    // Filter A & Filter B & Filter Env
    std::atomic<float>* pFltAOn_ = nullptr;
    std::atomic<float>* pFltAMode_ = nullptr;
    std::atomic<float>* pFltAKbd_ = nullptr;
    std::atomic<float>* pFltAEnv_ = nullptr;
    std::atomic<float>* pFltAFreq_ = nullptr;
    std::atomic<float>* pFltARes_ = nullptr;

    std::atomic<float>* pFltBOn_ = nullptr;
    std::atomic<float>* pFltBMode_ = nullptr;
    std::atomic<float>* pFltBKbd_ = nullptr;
    std::atomic<float>* pFltBEnv_ = nullptr;
    std::atomic<float>* pFltBFreq_ = nullptr;
    std::atomic<float>* pFltBRes_ = nullptr;

    std::atomic<float>* pFEnvAtk_ = nullptr;
    std::atomic<float>* pFEnvDec_ = nullptr;
    std::atomic<float>* pFEnvSus_ = nullptr;
    std::atomic<float>* pFEnvRel_ = nullptr;
    std::atomic<float>* pFEnvInv_ = nullptr;
    std::atomic<float>* pFEnvAmt_ = nullptr;

    // Shaper & Routing
    std::atomic<float>* pShaperOn_ = nullptr;
    std::atomic<float>* pShaperMode_ = nullptr;
    std::atomic<float>* pShaperAmt_ = nullptr;

    std::atomic<float>* pRouteOscAToA_ = nullptr;
    std::atomic<float>* pRouteOscAToB_ = nullptr;
    std::atomic<float>* pRouteOscBToA_ = nullptr;
    std::atomic<float>* pRouteOscBToB_ = nullptr;
    std::atomic<float>* pRouteFltBToA_ = nullptr;

    // Velocity & Mod Wheel
    std::atomic<float>* pVelLvlA_ = nullptr;
    std::atomic<float>* pVelLvlB_ = nullptr;
    std::atomic<float>* pVelFEnv_ = nullptr;
    std::atomic<float>* pVelAtk_ = nullptr;
    std::atomic<float>* pVelShift_ = nullptr;
    std::atomic<float>* pVelMod_ = nullptr;
    std::atomic<float>* pVelTarget_ = nullptr;

    std::atomic<float>* pMWIndex_ = nullptr;
    std::atomic<float>* pMWShift_ = nullptr;
    std::atomic<float>* pMWFilter_ = nullptr;
    std::atomic<float>* pMWMod_ = nullptr;
    std::atomic<float>* pMWTarget_ = nullptr;

    // Play & Master
    std::atomic<float>* pPolyphony_ = nullptr;
    std::atomic<float>* pPorta_ = nullptr;
    std::atomic<float>* pLegato_ = nullptr;
    std::atomic<float>* pPBRange_ = nullptr;
    std::atomic<float>* pMasterVol_ = nullptr;
    std::atomic<float>* pMasterSpread_ = nullptr;

    // Smoothers
    juce::SmoothedValue<float> smoothIndexA_, smoothMotionA_, smoothShiftA_, smoothVolA_;
    juce::SmoothedValue<float> smoothIndexB_, smoothMotionB_, smoothShiftB_, smoothVolB_;
    juce::SmoothedValue<float> smoothFltAFreq_, smoothFltARes_, smoothFltBFreq_, smoothFltBRes_;
    juce::SmoothedValue<float> smoothShaperAmt_, smoothMasterVol_, smoothSpread_;

    std::atomic<float> currentPitchBendNorm_ { 0.0f };
    std::atomic<float> currentModWheelNorm_ { 0.0f };
    std::atomic<int> telemetryActiveVoices_ { 0 };
    std::atomic<float> telemetryPeakL_ { 0.0f };
    std::atomic<float> telemetryPeakR_ { 0.0f };
    std::atomic<float> telemetryGrainPosA_ { 0.0f };
    std::atomic<float> telemetryGrainPosB_ { 0.0f };
    std::atomic<std::uint64_t> telemetryNoteCounter_ { 0 };
    dsp::HostTempoInfo fallbackTempo_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GraintableSynthProcessor)
};

} // namespace graintable
