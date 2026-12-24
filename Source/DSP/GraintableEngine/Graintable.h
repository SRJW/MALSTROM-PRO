#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace graintable::dsp
{

enum class GraintableCategory
{
    Analog = 0,
    Digital,
    Metallic,
    Organic,
    VocalLike,
    Noise,
    Textures,
    Experimental
};

[[nodiscard]] const char* categoryToString(GraintableCategory category) noexcept;

enum class MotionPattern
{
    Forward = 0,
    ForwardBackward
};

struct Grain
{
    static constexpr std::size_t kLength = 1024;
    static constexpr std::size_t kMask = kLength - 1;
    static constexpr std::size_t kNumMipLevels = 10;
    static constexpr std::array<std::size_t, kNumMipLevels> kMaxHarmonics = {
        511, 256, 128, 64, 32, 16, 8, 4, 2, 1
    };

    // mipLevels[0] is full-bandwidth normalized grain; higher levels are band-limited
    std::array<std::array<float, kLength>, kNumMipLevels> mipLevels {};

    void buildFromSamples(const std::array<float, kLength>& rawSamples,
                         bool removeDC = true,
                         bool normalizePeak = true);

    [[nodiscard]] float readSample(std::size_t mipLevel, float normalizedPhase) const noexcept;
};

struct Graintable
{
    std::string id;
    std::string name;
    GraintableCategory category = GraintableCategory::Analog;
    MotionPattern motionPattern = MotionPattern::ForwardBackward;
    float defaultMotionRateGrainsPerSec = 12.0f;
    std::vector<Grain> grains;

    [[nodiscard]] std::size_t numGrains() const noexcept { return grains.size(); }

    // Selects appropriate mip level for effective frequency f_eff = f0 * max(1, shiftRatio)
    [[nodiscard]] static std::size_t selectMipLevel(float effectiveFreqHz, float sampleRate) noexcept;

    // Samples across adjacent grains with cubic Hermite within grain + linear morph between grains
    [[nodiscard]] float sampleAt(float grainIndex,
                                 std::size_t mipLevel,
                                 float normalizedPhase) const noexcept;
};

} // namespace graintable::dsp
