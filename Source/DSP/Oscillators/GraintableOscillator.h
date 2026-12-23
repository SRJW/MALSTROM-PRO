#pragma once

#include "DSP/GraintableEngine/Graintable.h"

namespace graintable::dsp
{

class GraintableOscillator
{
public:
    struct Params
    {
        bool enabled = true;
        float index0to127 = 0.0f;   // 0..127
        float motion0to1 = 0.5f;    // 0 = static, 0.5 = normal, 1.0 = fast
        float shiftMinus1to1 = 0.0f;// -1..+1 (-2..+2 octaves formant shift)
        int octave = 0;             // -4..+4
        int semi = 0;               // 0..+12
        float cent = 0.0f;          // -50..+50
        float volume = 0.8f;        // 0..1
    };

    void setGraintable(const Graintable* table) noexcept;
    void reset() noexcept;
    void noteOn(float index0to127, bool resetPhase = true) noexcept;

    [[nodiscard]] float processSample(double sampleRate,
                                      float baseMidiNote,
                                      float pitchBendSemitones,
                                      const Params& params,
                                      float indexMod = 0.0f,
                                      float motionMod = 0.0f,
                                      float shiftMod = 0.0f,
                                      float pitchModSemitones = 0.0f) noexcept;

    [[nodiscard]] float getCurrentGrainPosition() const noexcept { return grainPos_; }

private:
    static constexpr float kShiftCrossfadeWidth = 0.125f;

    const Graintable* table_ = nullptr;
    float pitchPhase_ = 0.0f;
    float grainPos_ = 0.0f;
    float motionDirection_ = 1.0f;
    float lastIndexParam_ = 0.0f;
    bool hasStarted_ = false;
};

} // namespace graintable::dsp
