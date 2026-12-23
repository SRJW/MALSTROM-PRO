#include "DSP/Envelopes/ADSREnvelope.h"

#include <algorithm>
#include <cmath>

namespace graintable::dsp
{

namespace
{
inline float calcExpCoeff(float timeSec, double sampleRate, float targetRatio) noexcept
{
    const float clampedTime = std::max(0.0005f, timeSec);
    const float samples = clampedTime * static_cast<float>(std::max(8000.0, sampleRate));
    return std::exp(-std::log((1.0f + targetRatio) / targetRatio) / samples);
}
} // namespace

void ADSREnvelope::prepare(double sampleRate) noexcept
{
    sampleRate_ = std::max(8000.0, sampleRate);
}

void ADSREnvelope::reset() noexcept
{
    stage_ = Stage::Idle;
    value_ = 0.0f;
}

void ADSREnvelope::noteOn(bool retrigger) noexcept
{
    if (retrigger || stage_ == Stage::Idle)
        stage_ = Stage::Attack;
}

void ADSREnvelope::noteOff() noexcept
{
    if (stage_ != Stage::Idle)
        stage_ = Stage::Release;
}

float ADSREnvelope::processSample(const Params& params) noexcept
{
    const float sustain = std::clamp(params.sustainLevel, 0.0f, 1.0f);

    switch (stage_)
    {
        case Stage::Idle:
            value_ = 0.0f;
            break;

        case Stage::Attack:
        {
            // Analog-style convex attack targeting 1.25 for crisp arrival at 1.0
            constexpr float targetRatioA = 0.3f;
            const float coeff = calcExpCoeff(params.attackSec, sampleRate_, targetRatioA);
            const float base = (1.0f + targetRatioA) * (1.0f - coeff);
            value_ = base + value_ * coeff;
            if (value_ >= 1.0f)
            {
                value_ = 1.0f;
                stage_ = Stage::Decay;
            }
            break;
        }

        case Stage::Decay:
        {
            constexpr float targetRatioDR = 0.0001f;
            const float coeff = calcExpCoeff(params.decaySec, sampleRate_, targetRatioDR);
            const float base = (sustain - targetRatioDR) * (1.0f - coeff);
            value_ = base + value_ * coeff;
            if (value_ <= sustain + 1e-5f)
            {
                value_ = sustain;
                stage_ = Stage::Sustain;
            }
            break;
        }

        case Stage::Sustain:
            value_ = sustain;
            break;

        case Stage::Release:
        {
            constexpr float targetRatioDR = 0.0001f;
            const float coeff = calcExpCoeff(params.releaseSec, sampleRate_, targetRatioDR);
            const float base = (-targetRatioDR) * (1.0f - coeff);
            value_ = base + value_ * coeff;
            if (value_ <= 1e-5f)
            {
                value_ = 0.0f;
                stage_ = Stage::Idle;
            }
            break;
        }
    }

    return value_;
}

} // namespace graintable::dsp
