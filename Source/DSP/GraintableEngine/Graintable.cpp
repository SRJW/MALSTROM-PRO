#include "DSP/GraintableEngine/Graintable.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace graintable::dsp
{

const char* categoryToString(GraintableCategory category) noexcept
{
    switch (category)
    {
        case GraintableCategory::Analog:       return "Analog";
        case GraintableCategory::Digital:      return "Digital";
        case GraintableCategory::Metallic:     return "Metallic";
        case GraintableCategory::Organic:      return "Organic";
        case GraintableCategory::VocalLike:    return "Vocal-like";
        case GraintableCategory::Noise:        return "Noise";
        case GraintableCategory::Textures:     return "Textures";
        case GraintableCategory::Experimental: return "Experimental";
    }
    return "Analog";
}

void Grain::buildFromSamples(const std::array<float, kLength>& rawSamples, bool removeDC, bool normalizePeak)
{
    std::vector<std::complex<double>> spectrum(kLength);
    double peak = 0.0;
    double mean = 0.0;

    for (std::size_t i = 0; i < kLength; ++i)
        mean += static_cast<double>(rawSamples[i]);
    mean /= static_cast<double>(kLength);

    for (std::size_t i = 0; i < kLength; ++i)
    {
        const double v = static_cast<double>(rawSamples[i]) - (removeDC ? mean : 0.0);
        peak = std::max(peak, std::abs(v));
        spectrum[i] = std::complex<double>(v, 0.0);
    }

    const double normScale = (normalizePeak && peak > 1e-8) ? (1.0 / peak) : 1.0;
    for (std::size_t i = 0; i < kLength; ++i)
        spectrum[i] *= normScale;

    // Forward FFT once
    fftRadix2(spectrum, false);
    if (removeDC)
        spectrum[0] = {0.0, 0.0};

    // Build band-limited mipmap levels
    std::vector<std::complex<double>> filtered(kLength);
    for (std::size_t level = 0; level < kNumMipLevels; ++level)
    {
        const std::size_t maxHarm = kMaxHarmonics[level];
        std::fill(filtered.begin(), filtered.end(), std::complex<double>(0.0, 0.0));
        filtered[0] = spectrum[0];

        const std::size_t taperStart = (maxHarm > 8) ? static_cast<std::size_t>(maxHarm * 0.85) : maxHarm;

        for (std::size_t k = 1; k <= maxHarm && k < kLength / 2; ++k)
        {
            double weight = 1.0;
            if (k > taperStart && maxHarm > taperStart)
            {
                const double t = static_cast<double>(k - taperStart)
                                 / static_cast<double>(maxHarm - taperStart);
                weight = 0.5 * (1.0 + std::cos(kPi * t));
            }
            filtered[k] = spectrum[k] * weight;
            filtered[kLength - k] = spectrum[kLength - k] * weight;
        }

        fftRadix2(filtered, true);

        for (std::size_t i = 0; i < kLength; ++i)
        {
            const float val = static_cast<float>(filtered[i].real());
            mipLevels[level][i] = std::isfinite(val) ? val : 0.0f;
        }
    }
}

float Grain::readSample(std::size_t mipLevel, float normalizedPhase) const noexcept
{
    const auto clampedLevel = std::min(mipLevel, kNumMipLevels - 1);
    return hermiteInterpolatePeriodic(mipLevels[clampedLevel].data(), kMask, normalizedPhase);
}

std::size_t Graintable::selectMipLevel(float effectiveFreqHz, float sampleRate) noexcept
{
    const float safeFreq = std::max(10.0f, effectiveFreqHz);
    const float nyquistGuard = 0.45f * std::max(8000.0f, sampleRate);
    const float maxAllowedHarmonic = nyquistGuard / safeFreq;

    for (std::size_t level = 0; level < Grain::kNumMipLevels; ++level)
    {
        if (static_cast<float>(Grain::kMaxHarmonics[level]) <= maxAllowedHarmonic)
            return level;
    }
    return Grain::kNumMipLevels - 1;
}

float Graintable::sampleAt(float grainIndex,
                           std::size_t mipLevel,
                           float normalizedPhase) const noexcept
{
    if (grains.empty())
        return 0.0f;

    if (grains.size() == 1)
        return grains[0].readSample(mipLevel, normalizedPhase);

    const float maxIdx = static_cast<float>(grains.size() - 1);
    const float clamped = std::clamp(grainIndex, 0.0f, maxIdx);
    const auto idxA = static_cast<std::size_t>(clamped);
    const float frac = clamped - static_cast<float>(idxA);

    if (frac <= 1e-6f || idxA >= grains.size() - 1)
        return grains[idxA].readSample(mipLevel, normalizedPhase);

    const float sampleA = grains[idxA].readSample(mipLevel, normalizedPhase);
    const float sampleB = grains[idxA + 1].readSample(mipLevel, normalizedPhase);
    return sampleA + frac * (sampleB - sampleA);
}

} // namespace graintable::dsp
