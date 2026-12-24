#include "DSP/Shaper/WaveShaper.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <cmath>

namespace graintable::dsp
{

const char* WaveShaper::getModeName(ShaperMode mode) noexcept
{
    switch (mode)
    {
        case ShaperMode::Sine:     return "Sine";
        case ShaperMode::Saturate: return "Saturate";
        case ShaperMode::Clip:     return "Clip";
        case ShaperMode::Quant:    return "Quant";
        case ShaperMode::Noise:    return "Noise";
        case ShaperMode::NumModes: break;
    }
    return "Saturate";
}

void WaveShaper::prepare(double sampleRate) noexcept
{
    sampleRate_ = std::max(8000.0, sampleRate);
    reset(rngState_);
}

void WaveShaper::reset(std::uint32_t seed) noexcept
{
    prevInput_ = 0.0f;
    lpState1_ = 0.0f;
    lpState2_ = 0.0f;
    rngState_ = (seed != 0u) ? seed : 0xA5A51234u;
}

float WaveShaper::nextNoise() noexcept
{
    std::uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return (static_cast<float>(x & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu)) * 2.0f - 1.0f;
}

float WaveShaper::shapeNonlinear(float x, ShaperMode mode, float amt) noexcept
{
    switch (mode)
    {
        case ShaperMode::Sine:
        {
            // Smooth sinusoidal folding
            const float drive = 1.0f + amt * 5.0f;
            return std::sin(drive * x * static_cast<float>(kPi * 0.5));
        }

        case ShaperMode::Saturate:
        {
            const float drive = 1.0f + amt * 9.0f;
            const float norm = std::tanh(drive);
            return std::tanh(drive * x) / (norm > 1e-5f ? norm : 1.0f);
        }

        case ShaperMode::Clip:
        {
            const float drive = 1.0f + amt * 12.0f;
            return std::clamp(drive * x, -1.0f, 1.0f);
        }

        default:
            return x;
    }
}

float WaveShaper::processSample(float input, const ShaperParams& params) noexcept
{
    if (!params.enabled)
        return input;

    input = sanitizeSample(input);
    const float amt = std::clamp(params.amount, 0.0f, 1.0f);

    if (amt <= 1e-5f)
    {
        prevInput_ = input;
        return input;
    }

    if (params.mode == ShaperMode::Quant)
    {
        // Bit/step quantization from 64 steps down to 2 steps
        const float levels = 64.0f * std::pow(2.0f / 64.0f, amt);
        const float quantized = std::round(input * levels) / levels;
        const float blend = std::min(1.0f, amt * 4.0f);
        return sanitizeSample(input + blend * (quantized - input));
    }

    if (params.mode == ShaperMode::Noise)
    {
        // Multiplicative noise modulation (Malström Shaper Noise mode)
        const float n = nextNoise();
        const float modSig = input * n * 1.4f;
        return sanitizeSample((1.0f - amt) * input + amt * modSig);
    }

    // 2x oversampled processing for nonlinear modes (Sine, Saturate, Clip)
    const float mid = 0.5f * (prevInput_ + input);
    prevInput_ = input;

    const float s0 = shapeNonlinear(mid, params.mode, amt);
    const float s1 = shapeNonlinear(input, params.mode, amt);

    // 2-pole anti-aliasing lowpass before decimation (fc ~ 0.45 * fs on 2x rate)
    constexpr float alpha = 0.72f;
    lpState1_ += alpha * (s0 - lpState1_);
    lpState2_ += alpha * (lpState1_ - lpState2_);

    lpState1_ += alpha * (s1 - lpState1_);
    lpState2_ += alpha * (lpState1_ - lpState2_);

    const float shaped = lpState2_;
    // Blend smoothly near amt == 0 for click-free engagement
    const float wet = std::min(1.0f, amt * 3.0f);
    return sanitizeSample(input + wet * (shaped - input));
}

} // namespace graintable::dsp
