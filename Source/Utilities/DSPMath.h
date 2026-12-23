#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

namespace graintable::dsp
{

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kTwoPi = 2.0 * kPi;

[[nodiscard]] inline float wrap01(float phase) noexcept
{
    phase -= std::floor(phase);
    if (phase < 0.0f)
        phase += 1.0f;
    return phase;
}

[[nodiscard]] inline double wrap01(double phase) noexcept
{
    phase -= std::floor(phase);
    if (phase < 0.0)
        phase += 1.0;
    return phase;
}

[[nodiscard]] inline float midiNoteToHz(float midiNote) noexcept
{
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

[[nodiscard]] inline float sanitizeSample(float x) noexcept
{
    if (!std::isfinite(x))
        return 0.0f;
    return x;
}

[[nodiscard]] inline float softLimit(float x) noexcept
{
    x = sanitizeSample(x);
    constexpr float kThresh = 0.85f;
    constexpr float kHeadroom = 1.0f - kThresh;
    const float ax = std::abs(x);
    if (ax <= kThresh)
        return x;

    const float excess = (ax - kThresh) / kHeadroom;
    const float limited = kThresh + kHeadroom * std::tanh(excess);
    return (x >= 0.0f) ? limited : -limited;
}

// 4-point, 3rd-order Hermite cubic interpolation on a periodic table of length N (power of 2)
[[nodiscard]] inline float hermiteInterpolatePeriodic(const float* table,
                                                      std::size_t tableMask,
                                                      float normalizedPhase) noexcept
{
    const float pos = wrap01(normalizedPhase) * static_cast<float>(tableMask + 1);
    const auto idx1 = static_cast<std::size_t>(pos) & tableMask;
    const float t = pos - std::floor(pos);

    const std::size_t idx0 = (idx1 - 1) & tableMask;
    const std::size_t idx2 = (idx1 + 1) & tableMask;
    const std::size_t idx3 = (idx1 + 2) & tableMask;

    const float y0 = table[idx0];
    const float y1 = table[idx1];
    const float y2 = table[idx2];
    const float y3 = table[idx3];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * t + c2) * t + c1) * t + c0;
}

// In-place radix-2 Cooley-Tukey FFT (used offline/init-time for mipmap generation, never on audio thread)
inline void fftRadix2(std::vector<std::complex<double>>& data, bool inverse)
{
    const std::size_t n = data.size();
    if (n <= 1)
        return;

    // Bit-reversal permutation
    for (std::size_t i = 1, j = 0; i < n; ++i)
    {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(data[i], data[j]);
    }

    for (std::size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = kTwoPi / static_cast<double>(len) * (inverse ? 1.0 : -1.0);
        const std::complex<double> wlen(std::cos(ang), std::sin(ang));
        for (std::size_t i = 0; i < n; i += len)
        {
            std::complex<double> w(1.0, 0.0);
            for (std::size_t j = 0; j < len / 2; ++j)
            {
                const auto u = data[i + j];
                const auto v = data[i + j + len / 2] * w;
                data[i + j] = u + v;
                data[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }

    if (inverse)
    {
        const double invN = 1.0 / static_cast<double>(n);
        for (auto& x : data)
            x *= invN;
    }
}

} // namespace graintable::dsp
