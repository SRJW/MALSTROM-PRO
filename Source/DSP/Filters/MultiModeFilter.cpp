#include "DSP/Filters/MultiModeFilter.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <cmath>

namespace graintable::dsp
{

const char* MultiModeFilter::getModeName(FilterMode mode) noexcept
{
    switch (mode)
    {
        case FilterMode::LP12:      return "LP12";
        case FilterMode::BP12:      return "BP12";
        case FilterMode::CombPlus:  return "Comb +";
        case FilterMode::CombMinus: return "Comb -";
        case FilterMode::AM:        return "AM";
        case FilterMode::NumModes:  break;
    }
    return "LP12";
}

float MultiModeFilter::normToFreqHz(float norm0to1) noexcept
{
    const float c = std::clamp(norm0to1, 0.0f, 1.0f);
    return 20.0f * std::pow(1000.0f, c); // 20 Hz -> 20,000 Hz
}

float MultiModeFilter::freqHzToNorm(float freqHz) noexcept
{
    const float c = std::clamp(freqHz, 20.0f, 20000.0f);
    return std::log(c / 20.0f) / std::log(1000.0f);
}

void MultiModeFilter::prepare(double sampleRate) noexcept
{
    sampleRate_ = std::max(8000.0, sampleRate);
    if (combBuffer_.size() != kCombBufferSize)
        combBuffer_.assign(kCombBufferSize, 0.0f);
    reset();
}

void MultiModeFilter::reset() noexcept
{
    ic1eq_ = 0.0f;
    ic2eq_ = 0.0f;
    smoothedFreqHz_ = -1.0f;
    smoothedRes_ = -1.0f;
    combWriteIdx_ = 0;
    combLpState_ = 0.0f;
    amPhase_ = 0.0f;
    if (!combBuffer_.empty())
        std::fill(combBuffer_.begin(), combBuffer_.end(), 0.0f);
}

float MultiModeFilter::processSample(float input,
                                     const FilterParams& params,
                                     float voiceMidiNote,
                                     float filterEnvModOctaves,
                                     float modBFilterOctaves) noexcept
{
    if (!params.enabled)
        return input;

    input = sanitizeSample(input);

    // Smooth cutoff & resonance slightly per sample to eliminate zipper/clicks
    const float baseFreq = std::clamp(params.freqHz, 20.0f, 20000.0f);
    const float targetRes = std::clamp(params.resonance, 0.0f, 1.0f);
    if (smoothedFreqHz_ < 0.0f)
    {
        smoothedFreqHz_ = baseFreq;
        smoothedRes_ = targetRes;
    }
    else
    {
        smoothedFreqHz_ += 0.02f * (baseFreq - smoothedFreqHz_);
        smoothedRes_ += 0.02f * (targetRes - smoothedRes_);
    }

    float totalOctaves = modBFilterOctaves;
    if (params.envEnabled)
        totalOctaves += filterEnvModOctaves;
    if (params.kbdTracking)
        totalOctaves += (voiceMidiNote - 60.0f) / 12.0f;

    const float nyquistLimit = static_cast<float>(0.45 * sampleRate_);
    const float effectiveFreq = std::clamp(smoothedFreqHz_ * std::pow(2.0f, totalOctaves),
                                           20.0f,
                                           std::min(20000.0f, nyquistLimit));

    switch (params.mode)
    {
        case FilterMode::LP12:
        case FilterMode::BP12:
        {
            const float g = std::tan(static_cast<float>(kPi) * effectiveFreq / static_cast<float>(sampleRate_));
            const float k = 2.0f - 1.97f * std::pow(smoothedRes_, 0.65f); // Q ~ 0.5 .. 10+
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;

            const float v3 = input - ic2eq_;
            const float v1 = a1 * ic1eq_ + a2 * v3;
            const float v2 = ic2eq_ + a2 * ic1eq_ + a3 * v3;

            // Gentle saturation on state when resonance is high to guarantee bounded self-oscillation
            const float satDrive = 0.85f + 0.9f * smoothedRes_;
            ic1eq_ = sanitizeSample(std::tanh((2.0f * v1 - ic1eq_) * satDrive) / satDrive);
            ic2eq_ = sanitizeSample(2.0f * v2 - ic2eq_);

            if (params.mode == FilterMode::LP12)
                return sanitizeSample(v2);

            // BP12 normalized gain compensation so bandpass stays audible across Q
            const float bpNorm = 1.0f + 0.35f * k;
            return sanitizeSample(v1 * bpNorm);
        }

        case FilterMode::CombPlus:
        case FilterMode::CombMinus:
        {
            if (combBuffer_.empty())
                return input;

            const float delaySamples = std::clamp(static_cast<float>(sampleRate_) / effectiveFreq,
                                                2.0f,
                                                static_cast<float>(kCombBufferSize - 4));

            // 4-point Hermite read at fractional delay
            const float readPosF = static_cast<float>(combWriteIdx_) - delaySamples;
            const float wrappedPos = readPosF - std::floor(readPosF / static_cast<float>(kCombBufferSize))
                                                * static_cast<float>(kCombBufferSize);
            const auto idx1 = static_cast<std::size_t>(wrappedPos) & kCombMask;
            const float t = wrappedPos - std::floor(wrappedPos);

            const float y0 = combBuffer_[(idx1 - 1) & kCombMask];
            const float y1 = combBuffer_[idx1];
            const float y2 = combBuffer_[(idx1 + 1) & kCombMask];
            const float y3 = combBuffer_[(idx1 + 2) & kCombMask];

            const float c0 = y1;
            const float c1 = 0.5f * (y2 - y0);
            const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            const float delayed = ((c3 * t + c2) * t + c1) * t + c0;

            // Slight HF damping + soft clip in feedback path for stability
            combLpState_ += 0.78f * (delayed - combLpState_);

            const float fbMag = 0.94f * std::pow(smoothedRes_, 0.6f);
            const float fbGain = (params.mode == FilterMode::CombPlus) ? fbMag : -fbMag;

            const float inputAtten = 1.0f - 0.45f * fbMag;
            const float out = sanitizeSample(inputAtten * input + fbGain * std::tanh(combLpState_));

            combBuffer_[combWriteIdx_] = out;
            combWriteIdx_ = (combWriteIdx_ + 1) & kCombMask;
            return out;
        }

        case FilterMode::AM:
        {
            const float carrier = std::sin(static_cast<float>(kTwoPi) * amPhase_);
            amPhase_ = wrap01(amPhase_ + effectiveFreq / static_cast<float>(sampleRate_));
            const float amSignal = input * carrier;
            return sanitizeSample((1.0f - smoothedRes_) * input + smoothedRes_ * amSignal);
        }

        case FilterMode::NumModes:
            break;
    }

    return input;
}

} // namespace graintable::dsp
