#pragma once

#include <cstdint>

namespace graintable::dsp
{

enum class ShaperMode
{
    Sine = 0,
    Saturate,
    Clip,
    Quant,
    Noise,
    NumModes
};

struct ShaperParams
{
    bool enabled = false;
    ShaperMode mode = ShaperMode::Saturate;
    float amount = 0.35f; // 0..1
};

class WaveShaper
{
public:
    void prepare(double sampleRate) noexcept;
    void reset(std::uint32_t seed = 0xA5A51234u) noexcept;

    [[nodiscard]] float processSample(float input, const ShaperParams& params) noexcept;
    [[nodiscard]] static const char* getModeName(ShaperMode mode) noexcept;

private:
    float shapeNonlinear(float x, ShaperMode mode, float amt) noexcept;
    float nextNoise() noexcept;

    double sampleRate_ = 44100.0;
    float prevInput_ = 0.0f;
    float lpState1_ = 0.0f;
    float lpState2_ = 0.0f;
    std::uint32_t rngState_ = 0xA5A51234u;
};

} // namespace graintable::dsp
