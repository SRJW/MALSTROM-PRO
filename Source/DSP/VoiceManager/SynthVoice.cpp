#include "DSP/VoiceManager/SynthVoice.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <cmath>

namespace graintable::dsp
{

namespace
{
inline bool targetsA(int targetAB) noexcept { return targetAB == 0 || targetAB == 1; }
inline bool targetsB(int targetAB) noexcept { return targetAB == 2 || targetAB == 1; }
inline bool targetsA(ModTarget t) noexcept { return t == ModTarget::A || t == ModTarget::Both; }
inline bool targetsB(ModTarget t) noexcept { return t == ModTarget::B || t == ModTarget::Both; }

inline float bipolarVelocityGain(float amount, float velocity0to1) noexcept
{
    if (amount >= 0.0f)
        return 1.0f - amount * (1.0f - velocity0to1);
    return 1.0f + amount * velocity0to1;
}
} // namespace

void SynthVoice::prepare(double sampleRate) noexcept
{
    sampleRate_ = std::max(8000.0, sampleRate);
    envA_.prepare(sampleRate_);
    envB_.prepare(sampleRate_);
    filterEnv_.prepare(sampleRate_);
    voiceModA_.prepare(sampleRate_);
    voiceModB_.prepare(sampleRate_);
    filterA_.prepare(sampleRate_);
    filterB_.prepare(sampleRate_);
    shaper_.prepare(sampleRate_);
}

void SynthVoice::reset() noexcept
{
    active_ = false;
    held_ = false;
    midiNote_ = 60;
    currentMidiNote_ = 60.0f;
    targetMidiNote_ = 60.0f;
    velocity_ = 1.0f;
    age_ = 0;
    silentTailSamples_ = 0;
    oscA_.reset();
    oscB_.reset();
    envA_.reset();
    envB_.reset();
    filterEnv_.reset();
    voiceModA_.reset();
    voiceModB_.reset();
    filterA_.reset();
    filterB_.reset();
    shaper_.reset();
}

void SynthVoice::startNote(int midiNote,
                           float velocity0to1,
                           std::uint64_t ageCounter,
                           const Graintable* tableA,
                           const Graintable* tableB,
                           const SynthEngineParams& params,
                           bool retriggerEnvelopes,
                           float glideFromMidiNote) noexcept
{
    const bool wasActive = active_;
    active_ = true;
    held_ = true;
    midiNote_ = midiNote;
    targetMidiNote_ = static_cast<float>(midiNote);
    currentMidiNote_ = (glideFromMidiNote >= 0.0f) ? glideFromMidiNote : targetMidiNote_;
    velocity_ = std::clamp(velocity0to1, 0.0f, 1.0f);
    age_ = ageCounter;
    silentTailSamples_ = 0;

    oscA_.setGraintable(tableA);
    oscB_.setGraintable(tableB);

    if (!wasActive)
    {
        filterA_.reset();
        filterB_.reset();
        shaper_.reset(static_cast<std::uint32_t>(ageCounter * 2654435761u + 17u));
    }

    if (retriggerEnvelopes)
    {
        oscA_.noteOn(params.oscA.index0to127, !envA_.isActive());
        oscB_.noteOn(params.oscB.index0to127, !envB_.isActive());
        envA_.noteOn(true);
        envB_.noteOn(true);
        filterEnv_.noteOn(true);
        voiceModA_.noteOn(static_cast<std::uint32_t>(ageCounter * 1664525u + 1013904223u));
        voiceModB_.noteOn(static_cast<std::uint32_t>(ageCounter * 22695477u + 1u));
    }
    else
    {
        envA_.noteOn(false);
        envB_.noteOn(false);
        filterEnv_.noteOn(false);
    }
}

void SynthVoice::glideToNote(int midiNote, float velocity0to1, std::uint64_t ageCounter) noexcept
{
    held_ = true;
    midiNote_ = midiNote;
    targetMidiNote_ = static_cast<float>(midiNote);
    velocity_ = std::clamp(velocity0to1, 0.0f, 1.0f);
    age_ = ageCounter;
    silentTailSamples_ = 0;
}

void SynthVoice::stopNote() noexcept
{
    held_ = false;
    envA_.noteOff();
    envB_.noteOff();
    filterEnv_.noteOff();
}

void SynthVoice::updateTables(const Graintable* tableA, const Graintable* tableB) noexcept
{
    oscA_.setGraintable(tableA);
    oscB_.setGraintable(tableB);
}

void SynthVoice::processSample(const SynthEngineParams& params,
                               const HostTempoInfo& tempoInfo,
                               double blockSampleOffsetPPQ,
                               float globalModAVal,
                               float globalModBVal,
                               float& outLeft,
                               float& outRight) noexcept
{
    if (!active_)
    {
        outLeft = 0.0f;
        outRight = 0.0f;
        return;
    }

    // Portamento glide
    if (params.portamentoSec > 0.0005f)
    {
        const float coeff = std::exp(-1.0f / (params.portamentoSec * static_cast<float>(sampleRate_)));
        currentMidiNote_ = targetMidiNote_ + (currentMidiNote_ - targetMidiNote_) * coeff;
    }
    else
    {
        currentMidiNote_ = targetMidiNote_;
    }

    // Velocity modulation modifiers
    const float velAtkScale = std::pow(2.0f, params.velocityMod.attack * (velocity_ - 0.5f) * 4.0f);
    auto envAParams = params.envA;
    auto envBParams = params.envB;
    if (targetsA(params.velocityMod.targetAB))
        envAParams.attackSec = std::clamp(envAParams.attackSec * velAtkScale, 0.0005f, 12.0f);
    if (targetsB(params.velocityMod.targetAB))
        envBParams.attackSec = std::clamp(envBParams.attackSec * velAtkScale, 0.0005f, 12.0f);

    const float eA = params.oscA.enabled ? envA_.processSample(envAParams) : 0.0f;
    const float eB = params.oscB.enabled ? envB_.processSample(envBParams) : 0.0f;
    const float fEnvRaw = filterEnv_.processSample(params.filterEnv);

    // Modulators (One Shot runs per voice; cyclic runs globally or synced to host PPQ)
    const float rawModB = params.modB.enabled
        ? (params.modB.oneShot ? voiceModB_.processSample(params.modB, tempoInfo, blockSampleOffsetPPQ)
                               : globalModBVal)
        : 0.0f;

    const float rawModA = params.modA.enabled
        ? (params.modA.oneShot ? voiceModA_.processSample(params.modA, tempoInfo, blockSampleOffsetPPQ)
                               : globalModAVal)
        : 0.0f;

    // Velocity & Mod Wheel scaling for Modulator outputs
    const float velModGainA = targetsA(params.velocityMod.targetAB)
        ? bipolarVelocityGain(params.velocityMod.mod, velocity_) : 1.0f;
    const float velModGainB = targetsB(params.velocityMod.targetAB)
        ? bipolarVelocityGain(params.velocityMod.mod, velocity_) : 1.0f;

    const float mwModGainA = targetsA(params.modWheelMod.targetAB)
        ? std::clamp(1.0f + params.modWheelMod.mod * params.modWheel, 0.0f, 2.0f) : 1.0f;
    const float mwModGainB = targetsB(params.modWheelMod.targetAB)
        ? std::clamp(1.0f + params.modWheelMod.mod * params.modWheel, 0.0f, 2.0f) : 1.0f;

    const float effModB = rawModB * velModGainB * mwModGainB;
    const float modBCrossModScale = std::clamp(1.0f + effModB * params.modB.modAAmount, 0.0f, 2.0f);
    const float effModA = rawModA * velModGainA * mwModGainA * modBCrossModScale;

    // Velocity & Mod Wheel offsets for Osc A / B
    const float velShiftOffset = params.velocityMod.shift * (velocity_ - 0.5f) * 2.0f;
    const float mwIndexOffset = params.modWheelMod.index * params.modWheel * 127.0f;
    const float mwShiftOffset = params.modWheelMod.shift * params.modWheel * 1.0f;

    const float indexModA = (targetsA(params.modA.target) ? effModA * params.modA.indexAmount * 127.0f : 0.0f)
                          + (targetsA(params.modWheelMod.targetAB) ? mwIndexOffset : 0.0f);
    const float indexModB = (targetsB(params.modA.target) ? effModA * params.modA.indexAmount * 127.0f : 0.0f)
                          + (targetsB(params.modWheelMod.targetAB) ? mwIndexOffset : 0.0f);

    const float shiftModA = (targetsA(params.modA.target) ? effModA * params.modA.shiftAmount : 0.0f)
                          + (targetsA(params.velocityMod.targetAB) ? velShiftOffset : 0.0f)
                          + (targetsA(params.modWheelMod.targetAB) ? mwShiftOffset : 0.0f);
    const float shiftModB = (targetsB(params.modA.target) ? effModA * params.modA.shiftAmount : 0.0f)
                          + (targetsB(params.velocityMod.targetAB) ? velShiftOffset : 0.0f)
                          + (targetsB(params.modWheelMod.targetAB) ? mwShiftOffset : 0.0f);

    const float pitchModA = targetsA(params.modA.target) ? effModA * params.modA.pitchAmount * 12.0f : 0.0f;
    const float pitchModB = targetsB(params.modA.target) ? effModA * params.modA.pitchAmount * 12.0f : 0.0f;

    const float motionModA = targetsA(params.modB.target) ? effModB * params.modB.motionAmount * 0.5f : 0.0f;
    const float motionModB = targetsB(params.modB.target) ? effModB * params.modB.motionAmount * 0.5f : 0.0f;

    const float modBVolGainA = targetsA(params.modB.target)
        ? std::clamp(1.0f + effModB * params.modB.volAmount, 0.0f, 2.0f) : 1.0f;
    const float modBVolGainB = targetsB(params.modB.target)
        ? std::clamp(1.0f + effModB * params.modB.volAmount, 0.0f, 2.0f) : 1.0f;

    const float velGainA = bipolarVelocityGain(params.velocityMod.levelA, velocity_);
    const float velGainB = bipolarVelocityGain(params.velocityMod.levelB, velocity_);

    // Oscillators + pre-filter Amplitude Envelopes
    const float sigA = (params.oscA.enabled && eA > 0.0f)
        ? oscA_.processSample(sampleRate_, currentMidiNote_, params.pitchBendSemitones, params.oscA,
                              indexModA, motionModA, shiftModA, pitchModA)
            * eA * params.oscA.volume * velGainA * modBVolGainA
        : 0.0f;

    const float sigB = (params.oscB.enabled && eB > 0.0f)
        ? oscB_.processSample(sampleRate_, currentMidiNote_, params.pitchBendSemitones, params.oscB,
                              indexModB, motionModB, shiftModB, pitchModB)
            * eB * params.oscB.volume * velGainB * modBVolGainB
        : 0.0f;

    // Filter Envelope & Mod B -> Filter modulation
    const float fEnvVelGain = bipolarVelocityGain(params.velocityMod.filterEnv, velocity_);
    const float fEnvSigned = params.filterEnvInvert ? -fEnvRaw : fEnvRaw;
    const float filterEnvOctaves = fEnvSigned * params.filterEnvAmount * fEnvVelGain * 7.0f;

    const float modBToFilterAOct = targetsA(params.modB.target) ? effModB * params.modB.filterAmount * 6.0f : 0.0f;
    const float modBToFilterBOct = targetsB(params.modB.target) ? effModB * params.modB.filterAmount * 6.0f : 0.0f;
    const float mwToFilterAOct = targetsA(params.modWheelMod.targetAB) ? params.modWheelMod.filter * params.modWheel * 6.0f : 0.0f;
    const float mwToFilterBOct = targetsB(params.modWheelMod.targetAB) ? params.modWheelMod.filter * params.modWheel * 6.0f : 0.0f;

    float channelA = 0.0f;
    float channelB = 0.0f;
    VoiceRouter::routeSample(sigA, sigB,
                             params.routing,
                             params.shaper,
                             params.filterA,
                             params.filterB,
                             currentMidiNote_,
                             filterEnvOctaves,
                             modBToFilterAOct,
                             modBToFilterBOct,
                             mwToFilterAOct,
                             mwToFilterBOct,
                             shaper_,
                             filterA_,
                             filterB_,
                             channelA,
                             channelB);

    // Stereo Spread: Channel A pans left (-spread), Channel B pans right (+spread)
    const float spread = std::clamp(params.stereoSpread, 0.0f, 1.0f);
    const float panA = 0.5f * (1.0f - spread);
    const float panB = 0.5f * (1.0f + spread);

    const float gainAL = std::cos(panA * static_cast<float>(kPi * 0.5));
    const float gainAR = std::sin(panA * static_cast<float>(kPi * 0.5));
    const float gainBL = std::cos(panB * static_cast<float>(kPi * 0.5));
    const float gainBR = std::sin(panB * static_cast<float>(kPi * 0.5));

    outLeft = sanitizeSample(channelA * gainAL + channelB * gainBL);
    outRight = sanitizeSample(channelA * gainAR + channelB * gainBR);

    // Keep voice alive while envelopes OR filter resonance tail are active
    const bool envActive = (params.oscA.enabled && envA_.isActive())
                        || (params.oscB.enabled && envB_.isActive());
    if (!envActive && !held_)
    {
        if (std::abs(outLeft) + std::abs(outRight) < 1e-5f)
        {
            ++silentTailSamples_;
            if (silentTailSamples_ > static_cast<int>(0.02 * sampleRate_))
                active_ = false;
        }
        else
        {
            silentTailSamples_ = 0;
        }
    }
    else
    {
        silentTailSamples_ = 0;
    }
}

bool SynthVoice::isActive() const noexcept
{
    return active_;
}

bool SynthVoice::isReleasing() const noexcept
{
    return active_ && !held_;
}

float SynthVoice::getEnvelopeLevel() const noexcept
{
    return std::max(envA_.getCurrentValue(), envB_.getCurrentValue());
}

} // namespace graintable::dsp
