#pragma once

#include <cstddef>
#include <vector>

namespace graintable::dsp
{

enum class FilterMode
{
    LP12 = 0,
    BP12,
    CombPlus,
    CombMinus,
    AM,
    NumModes
};

struct FilterParams
{
    bool enabled = false;
    FilterMode mode = FilterMode::LP12;
    bool kbdTracking = false;
    bool envEnabled = true;
    float freqHz = 8000.0f; // 20..20000 Hz
    float resonance = 0.2f; // 0..1
};

class MultiModeFilter
{
public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    [[nodiscard]] float processSample(float input,
                                      const FilterParams& params,
                                      float voiceMidiNote,
                                      float filterEnvModOctaves,
                                      float modBFilterOctaves) noexcept;

    [[nodiscard]] static const char* getModeName(FilterMode mode) noexcept;
    [[nodiscard]] static float normToFreqHz(float norm0to1) noexcept;
    [[nodiscard]] static float freqHzToNorm(float freqHz) noexcept;

private:
    double sampleRate_ = 44100.0;

    // TPT SVF state
    float ic1eq_ = 0.0f;
    float ic2eq_ = 0.0f;
    float smoothedFreqHz_ = 8000.0f;
    float smoothedRes_ = 0.2f;

    // Comb filter preallocated circular buffer (power-of-2)
    static constexpr std::size_t kCombBufferSize = 16384;
    static constexpr std::size_t kCombMask = kCombBufferSize - 1;
    std::vector<float> combBuffer_;
    std::size_t combWriteIdx_ = 0;
    float combLpState_ = 0.0f;

    // AM internal sine oscillator phase
    float amPhase_ = 0.0f;
};

} // namespace graintable::dsp
