#include "DSP/Modulators/Modulator.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <cmath>

namespace graintable::dsp
{

namespace
{
// 16 musical beat divisions (in quarter-note beats per full LFO cycle)
// From slowest (8 bars = 32 beats) to fastest (1/32 = 0.125 beats)
constexpr std::array<float, Modulator::kNumSyncDivisions> kSyncBeats = {
    32.0f,       // 8/1
    16.0f,       // 4/1
    8.0f,        // 2/1
    4.0f,        // 1/1
    3.0f,        // 1/2D
    2.0f,        // 1/2
    4.0f / 3.0f, // 1/2T
    1.5f,        // 1/4D
    1.0f,        // 1/4
    2.0f / 3.0f, // 1/4T
    0.75f,       // 1/8D
    0.5f,        // 1/8
    1.0f / 3.0f, // 1/8T
    0.375f,      // 1/16D
    0.25f,       // 1/16
    0.125f       // 1/32
};

constexpr std::array<const char*, Modulator::kNumSyncDivisions> kSyncNames = {
    "8/1", "4/1", "2/1", "1/1", "1/2D", "1/2", "1/2T", "1/4D",
    "1/4", "1/4T", "1/8D", "1/8", "1/8T", "1/16D", "1/16", "1/32"
};
} // namespace

void Modulator::prepare(double sampleRate) noexcept
{
    sampleRate_ = std::max(8000.0, sampleRate);
}

void Modulator::reset() noexcept
{
    phase_ = 0.0;
    oneShotDone_ = false;
    lastPhaseWrap_ = 0.0;
    heldRandom_ = 0.0f;
    prevRandom_ = 0.0f;
    nextRandomVal_ = 0.0f;
}

void Modulator::noteOn(std::uint32_t seed) noexcept
{
    phase_ = 0.0;
    oneShotDone_ = false;
    lastPhaseWrap_ = 0.0;
    rngState_ = (seed != 0u) ? seed : 0x9E3779B9u;
    prevRandom_ = nextRandom();
    nextRandomVal_ = nextRandom();
    heldRandom_ = nextRandomVal_;
}

float Modulator::getSyncDivisionBeats(int divisionIndex) noexcept
{
    const int idx = std::clamp(divisionIndex, 0, kNumSyncDivisions - 1);
    return kSyncBeats[static_cast<std::size_t>(idx)];
}

int Modulator::rateNormToSyncIndex(float rateNorm) noexcept
{
    const float clamped = std::clamp(rateNorm, 0.0f, 1.0f);
    return std::clamp(static_cast<int>(std::lround(clamped * static_cast<float>(kNumSyncDivisions - 1))),
                      0, kNumSyncDivisions - 1);
}

float Modulator::rateNormToHz(float rateNorm) noexcept
{
    const float clamped = std::clamp(rateNorm, 0.0f, 1.0f);
    // Exponential musical LFO range: 0.05 Hz to 35.0 Hz
    return 0.05f * std::pow(700.0f, clamped);
}

const char* Modulator::getSyncDivisionName(int divisionIndex) noexcept
{
    const int idx = std::clamp(divisionIndex, 0, kNumSyncDivisions - 1);
    return kSyncNames[static_cast<std::size_t>(idx)];
}

const char* Modulator::getCurveName(ModCurve curve) noexcept
{
    switch (curve)
    {
        case ModCurve::Sine:            return "Sine";
        case ModCurve::Triangle:        return "Triangle";
        case ModCurve::SawUp:           return "Saw Up";
        case ModCurve::SawDown:         return "Saw Down";
        case ModCurve::Square:          return "Square";
        case ModCurve::RandomSH:        return "Random S&H";
        case ModCurve::SoftRandom:      return "Soft Random";
        case ModCurve::OneShotExpDecay: return "Exp Decay";
        case ModCurve::OneShotRampUp:   return "Ramp Env";
        case ModCurve::OneShotBell:     return "Bell Pulse";
        case ModCurve::PulseNarrow:     return "Pulse 25%";
        case ModCurve::PulseWide:       return "Pulse 75%";
        case ModCurve::Step2:           return "Gate 50%";
        case ModCurve::Step4Up:         return "Step 4 Up";
        case ModCurve::Step4Down:       return "Step 4 Down";
        case ModCurve::Step8Up:         return "Step 8 Up";
        case ModCurve::Step8Down:       return "Step 8 Down";
        case ModCurve::Gate16th:        return "Rhythm 16th";
        case ModCurve::GateSyncopated:  return "Syncopated";
        case ModCurve::Bounce:          return "Bounce";
        case ModCurve::Parabola:        return "Parabola";
        case ModCurve::SpikeDecay:      return "Spike Decay";
        case ModCurve::HarmonicWave:    return "Harmonic";
        case ModCurve::TripletStep:     return "Triplet Step";
        case ModCurve::NumCurves:       break;
    }
    return "Sine";
}

float Modulator::nextRandom() noexcept
{
    // xorshift32
    std::uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return (static_cast<float>(x & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu)) * 2.0f - 1.0f;
}

float Modulator::evaluateStaticCurve(ModCurve curve, float p) noexcept
{
    p = wrap01(p);
    switch (curve)
    {
        case ModCurve::Sine:
            return std::sin(static_cast<float>(kTwoPi) * p);

        case ModCurve::Triangle:
            if (p < 0.25f)      return 4.0f * p;
            if (p < 0.75f)      return 2.0f - 4.0f * p;
            return 4.0f * p - 4.0f;

        case ModCurve::SawUp:
            return 2.0f * p - 1.0f;

        case ModCurve::SawDown:
            return 1.0f - 2.0f * p;

        case ModCurve::Square:
            return (p < 0.5f) ? 1.0f : -1.0f;

        case ModCurve::RandomSH:
        {
            const int step = std::clamp(static_cast<int>(p * 6.0f), 0, 5);
            static constexpr std::array<float, 6> previewSteps { 0.65f, -0.35f, 0.90f, -0.80f, 0.20f, -0.55f };
            return previewSteps[static_cast<std::size_t>(step)];
        }

        case ModCurve::SoftRandom:
            return 0.72f * std::sin(9.0f * p) * std::cos(4.0f * p);

        case ModCurve::OneShotExpDecay:
            return std::exp(-5.0f * p) * (1.0f - p);

        case ModCurve::OneShotRampUp:
            return std::sin(static_cast<float>(kPi * 0.5) * p);

        case ModCurve::OneShotBell:
            return 0.5f * (1.0f - std::cos(static_cast<float>(kTwoPi) * p));

        case ModCurve::PulseNarrow:
            return (p < 0.25f) ? 1.0f : -1.0f;

        case ModCurve::PulseWide:
            return (p < 0.75f) ? 1.0f : -1.0f;

        case ModCurve::Step2:
            return (p < 0.5f) ? 1.0f : 0.0f;

        case ModCurve::Step4Up:
        {
            const int s = std::clamp(static_cast<int>(p * 4.0f), 0, 3);
            return -1.0f + (2.0f / 3.0f) * static_cast<float>(s);
        }

        case ModCurve::Step4Down:
        {
            const int s = std::clamp(static_cast<int>(p * 4.0f), 0, 3);
            return 1.0f - (2.0f / 3.0f) * static_cast<float>(s);
        }

        case ModCurve::Step8Up:
        {
            const int s = std::clamp(static_cast<int>(p * 8.0f), 0, 7);
            return -1.0f + (2.0f / 7.0f) * static_cast<float>(s);
        }

        case ModCurve::Step8Down:
        {
            const int s = std::clamp(static_cast<int>(p * 8.0f), 0, 7);
            return 1.0f - (2.0f / 7.0f) * static_cast<float>(s);
        }

        case ModCurve::Gate16th:
        {
            const int step = std::clamp(static_cast<int>(p * 16.0f), 0, 15);
            static constexpr std::array<float, 16> pat {
                1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 0.4f, -1.0f, 1.0f,
                1.0f, -1.0f, 0.7f, -1.0f, 1.0f, -1.0f, 1.0f, -0.5f
            };
            return pat[static_cast<std::size_t>(step)];
        }

        case ModCurve::GateSyncopated:
        {
            const int step = std::clamp(static_cast<int>(p * 8.0f), 0, 7);
            static constexpr std::array<float, 8> pat {
                1.0f, 1.0f, -1.0f, 0.8f, -1.0f, 1.0f, -1.0f, -0.4f
            };
            return pat[static_cast<std::size_t>(step)];
        }

        case ModCurve::Bounce:
        {
            // Bouncing ball curve: accelerating half-sine arches with decaying height
            const float warped = std::pow(p, 0.62f) * 4.0f;
            const float arch = warped - std::floor(warped);
            const float env = 1.0f - 0.72f * p;
            return env * std::sin(static_cast<float>(kPi) * arch) * 2.0f - 1.0f;
        }

        case ModCurve::Parabola:
        {
            const float u = 2.0f * p - 1.0f;
            return 1.0f - 2.0f * u * u;
        }

        case ModCurve::SpikeDecay:
            return 2.0f * std::exp(-7.0f * p) - 1.0f;

        case ModCurve::HarmonicWave:
            return 0.65f * std::sin(static_cast<float>(kTwoPi) * p)
                 + 0.35f * std::sin(static_cast<float>(kTwoPi) * 3.0f * p);

        case ModCurve::TripletStep:
        {
            const int s = std::clamp(static_cast<int>(p * 3.0f), 0, 2);
            return (s == 0) ? 1.0f : (s == 1 ? 0.0f : -1.0f);
        }

        case ModCurve::NumCurves:
            break;
    }
    return 0.0f;
}

float Modulator::evaluateCurve(ModCurve curve, float p) noexcept
{
    p = wrap01(p);
    if (curve == ModCurve::RandomSH)
        return heldRandom_;

    if (curve == ModCurve::SoftRandom)
    {
        const float t = 0.5f * (1.0f - std::cos(static_cast<float>(kPi) * p));
        return prevRandom_ + t * (nextRandomVal_ - prevRandom_);
    }

    return evaluateStaticCurve(curve, p);
}

float Modulator::processSample(const ModulatorParams& params,
                               const HostTempoInfo& tempoInfo,
                               double blockSampleOffsetPPQ) noexcept
{
    if (!params.enabled)
        return 0.0f;

    double freqHz = 1.0;
    if (params.sync)
    {
        const double bpm = std::clamp(tempoInfo.bpm, 20.0, 400.0);
        const int divIdx = rateNormToSyncIndex(params.rateNorm);
        const double cycleBeats = static_cast<double>(getSyncDivisionBeats(divIdx));
        freqHz = (bpm / 60.0) / std::max(0.0625, cycleBeats);
    }
    else
    {
        freqHz = static_cast<double>(rateNormToHz(params.rateNorm));
    }

    if (params.oneShot)
    {
        if (oneShotDone_)
        {
            // Rest cleanly at final value (0 for Decay/Bell, +1 for RampUp, 0 otherwise)
            if (params.curve == ModCurve::OneShotRampUp)
                return 1.0f;
            return 0.0f;
        }

        const double phaseInc = freqHz / sampleRate_;
        const float val = evaluateCurve(params.curve, static_cast<float>(phase_));
        phase_ += phaseInc;
        if (phase_ >= 1.0)
        {
            phase_ = 1.0;
            oneShotDone_ = true;
        }
        return sanitizeSample(val);
    }

    // Continuous LFO mode
    double evalPhase = phase_;
    if (params.sync && tempoInfo.isPlaying)
    {
        const int divIdx = rateNormToSyncIndex(params.rateNorm);
        const double cycleBeats = static_cast<double>(getSyncDivisionBeats(divIdx));
        const double currentPPQ = tempoInfo.ppqPosition + blockSampleOffsetPPQ;
        evalPhase = wrap01(currentPPQ / cycleBeats);

        if (evalPhase < lastPhaseWrap_)
        {
            prevRandom_ = nextRandomVal_;
            nextRandomVal_ = nextRandom();
            heldRandom_ = nextRandomVal_;
        }
        lastPhaseWrap_ = evalPhase;
        phase_ = evalPhase;
    }
    else
    {
        const double phaseInc = freqHz / sampleRate_;
        evalPhase = phase_;
        phase_ += phaseInc;
        if (phase_ >= 1.0)
        {
            phase_ -= std::floor(phase_);
            prevRandom_ = nextRandomVal_;
            nextRandomVal_ = nextRandom();
            heldRandom_ = nextRandomVal_;
        }
    }

    return sanitizeSample(evaluateCurve(params.curve, static_cast<float>(evalPhase)));
}

} // namespace graintable::dsp
