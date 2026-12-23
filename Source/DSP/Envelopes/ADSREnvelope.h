#pragma once

namespace graintable::dsp
{

class ADSREnvelope
{
public:
    struct Params
    {
        float attackSec = 0.005f;
        float decaySec = 0.25f;
        float sustainLevel = 0.8f; // 0..1
        float releaseSec = 0.30f;
    };

    enum class Stage
    {
        Idle = 0,
        Attack,
        Decay,
        Sustain,
        Release
    };

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void noteOn(bool retrigger = true) noexcept;
    void noteOff() noexcept;

    [[nodiscard]] float processSample(const Params& params) noexcept;
    [[nodiscard]] bool isActive() const noexcept { return stage_ != Stage::Idle; }
    [[nodiscard]] Stage getStage() const noexcept { return stage_; }
    [[nodiscard]] float getCurrentValue() const noexcept { return value_; }

private:
    double sampleRate_ = 44100.0;
    Stage stage_ = Stage::Idle;
    float value_ = 0.0f;
};

} // namespace graintable::dsp
