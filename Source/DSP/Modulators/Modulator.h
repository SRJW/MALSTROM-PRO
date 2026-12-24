#pragma once

#include <array>
#include <cstdint>

namespace graintable::dsp
{

enum class ModCurve
{
    Sine = 0,
    Triangle,
    SawUp,
    SawDown,
    Square,
    RandomSH,
    SoftRandom,
    OneShotExpDecay,
    OneShotRampUp,
    OneShotBell,
    PulseNarrow,
    PulseWide,
    Step2,
    Step4Up,
    Step4Down,
    Step8Up,
    Step8Down,
    Gate16th,
    GateSyncopated,
    Bounce,
    Parabola,
    SpikeDecay,
    HarmonicWave,
    TripletStep,
    NumCurves
};

enum class ModTarget
{
    A = 0,
    Both = 1,
    B = 2
};

struct ModulatorParams
{
    bool enabled = false;
    ModCurve curve = ModCurve::Sine;
    float rateNorm = 0.35f;   // 0..1 (maps to Hz when free, or 16 divisions when synced)
    bool sync = false;
    bool oneShot = false;
    ModTarget target = ModTarget::Both;

    // Mod A destinations (-1..+1)
    float pitchAmount = 0.0f;
    float indexAmount = 0.0f;
    float shiftAmount = 0.0f;

    // Mod B destinations (-1..+1)
    float motionAmount = 0.0f;
    float volAmount = 0.0f;
    float filterAmount = 0.0f;
    float modAAmount = 0.0f;
};

struct HostTempoInfo
{
    double bpm = 120.0;
    double ppqPosition = 0.0;
    bool isPlaying = false;
};

class Modulator
{
public:
    static constexpr int kNumSyncDivisions = 16;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void noteOn(std::uint32_t seed = 0x12345678u) noexcept;

    // Advances modulator by one sample and returns bipolar value in [-1, +1]
    [[nodiscard]] float processSample(const ModulatorParams& params,
                                      const HostTempoInfo& tempoInfo,
                                      double blockSampleOffsetPPQ = 0.0) noexcept;

    [[nodiscard]] static float getSyncDivisionBeats(int divisionIndex) noexcept;
    [[nodiscard]] static int rateNormToSyncIndex(float rateNorm) noexcept;
    [[nodiscard]] static float rateNormToHz(float rateNorm) noexcept;
    [[nodiscard]] static const char* getSyncDivisionName(int divisionIndex) noexcept;
    [[nodiscard]] static const char* getCurveName(ModCurve curve) noexcept;
    [[nodiscard]] static float evaluateStaticCurve(ModCurve curve, float phase01) noexcept;

    [[nodiscard]] bool isFinishedOneShot() const noexcept { return oneShotDone_; }

private:
    float evaluateCurve(ModCurve curve, float phase01) noexcept;
    float nextRandom() noexcept;

    double sampleRate_ = 44100.0;
    double phase_ = 0.0;
    bool oneShotDone_ = false;
    double lastPhaseWrap_ = 0.0;
    float heldRandom_ = 0.0f;
    float prevRandom_ = 0.0f;
    float nextRandomVal_ = 0.0f;
    std::uint32_t rngState_ = 0x9E3779B9u;
};

} // namespace graintable::dsp
