#pragma once

#include "DSP/Envelopes/ADSREnvelope.h"
#include "DSP/Filters/MultiModeFilter.h"
#include "DSP/GraintableEngine/Graintable.h"
#include "DSP/Modulators/Modulator.h"
#include "DSP/Oscillators/GraintableOscillator.h"
#include "DSP/Routing/VoiceRouter.h"
#include "DSP/Shaper/WaveShaper.h"

#include <cstdint>

namespace graintable::dsp
{

struct SynthEngineParams
{
    GraintableOscillator::Params oscA;
    ADSREnvelope::Params envA;
    int tableIndexA = 0;

    GraintableOscillator::Params oscB;
    ADSREnvelope::Params envB;
    int tableIndexB = 0;

    ModulatorParams modA;
    ModulatorParams modB;

    FilterParams filterA;
    FilterParams filterB;
    ADSREnvelope::Params filterEnv;
    bool filterEnvInvert = false;
    float filterEnvAmount = 0.0f; // 0..1

    ShaperParams shaper;
    RoutingParams routing;

    VelocityModParams velocityMod;
    ModWheelParams modWheelMod;

    int polyphony = 8;               // 1..16
    float portamentoSec = 0.0f;      // 0..2s
    bool legato = false;
    float pitchBendSemitones = 0.0f; // -range..+range
    float modWheel = 0.0f;           // 0..1

    float masterVolume = 0.8f;       // 0..1
    float stereoSpread = 0.25f;      // 0..1
};

class SynthVoice
{
public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    void startNote(int midiNote,
                   float velocity0to1,
                   std::uint64_t ageCounter,
                   const Graintable* tableA,
                   const Graintable* tableB,
                   const SynthEngineParams& params,
                   bool retriggerEnvelopes,
                   float glideFromMidiNote = -1.0f) noexcept;

    void glideToNote(int midiNote, float velocity0to1, std::uint64_t ageCounter) noexcept;
    void stopNote() noexcept;

    void updateTables(const Graintable* tableA, const Graintable* tableB) noexcept;

    void processSample(const SynthEngineParams& params,
                       const HostTempoInfo& tempoInfo,
                       double blockSampleOffsetPPQ,
                       float globalModAVal,
                       float globalModBVal,
                       float& outLeft,
                       float& outRight) noexcept;

    [[nodiscard]] bool isActive() const noexcept;
    [[nodiscard]] bool isHeld() const noexcept { return held_; }
    [[nodiscard]] bool isReleasing() const noexcept;
    [[nodiscard]] int getMidiNote() const noexcept { return midiNote_; }
    [[nodiscard]] float getCurrentPortamentoNote() const noexcept { return currentMidiNote_; }
    [[nodiscard]] std::uint64_t getAge() const noexcept { return age_; }
    [[nodiscard]] float getEnvelopeLevel() const noexcept;
    [[nodiscard]] float getOscAGrainPosition() const noexcept { return oscA_.getCurrentGrainPosition(); }
    [[nodiscard]] float getOscBGrainPosition() const noexcept { return oscB_.getCurrentGrainPosition(); }

private:
    double sampleRate_ = 44100.0;
    bool active_ = false;
    bool held_ = false;
    int midiNote_ = 60;
    float currentMidiNote_ = 60.0f;
    float targetMidiNote_ = 60.0f;
    float velocity_ = 1.0f;
    std::uint64_t age_ = 0;
    int silentTailSamples_ = 0;

    GraintableOscillator oscA_;
    GraintableOscillator oscB_;
    ADSREnvelope envA_;
    ADSREnvelope envB_;

    ADSREnvelope filterEnv_;
    Modulator voiceModA_;
    Modulator voiceModB_;
    MultiModeFilter filterA_;
    MultiModeFilter filterB_;
    WaveShaper shaper_;
};

} // namespace graintable::dsp
