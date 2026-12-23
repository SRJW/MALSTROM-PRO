#include "DSP/Oscillators/GraintableOscillator.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <cmath>

namespace graintable::dsp
{

void GraintableOscillator::setGraintable(const Graintable* table) noexcept
{
    if (table_ != table)
    {
        table_ = table;
        if (table_ != nullptr && table_->numGrains() > 0)
        {
            const float maxIdx = static_cast<float>(table_->numGrains() - 1);
            grainPos_ = std::clamp(grainPos_, 0.0f, maxIdx);
        }
        else
        {
            grainPos_ = 0.0f;
        }
    }
}

void GraintableOscillator::reset() noexcept
{
    pitchPhase_ = 0.0f;
    grainPos_ = 0.0f;
    motionDirection_ = 1.0f;
    lastIndexParam_ = 0.0f;
    hasStarted_ = false;
}

void GraintableOscillator::noteOn(float index0to127, bool resetPhase) noexcept
{
    if (resetPhase)
        pitchPhase_ = 0.0f;

    motionDirection_ = 1.0f;
    lastIndexParam_ = std::clamp(index0to127, 0.0f, 127.0f);
    hasStarted_ = true;

    if (table_ != nullptr && table_->numGrains() > 1)
    {
        const float norm = lastIndexParam_ / 127.0f;
        grainPos_ = norm * static_cast<float>(table_->numGrains() - 1);
    }
    else
    {
        grainPos_ = 0.0f;
    }
}

float GraintableOscillator::processSample(double sampleRate,
                                          float baseMidiNote,
                                          float pitchBendSemitones,
                                          const Params& params,
                                          float indexMod,
                                          float motionMod,
                                          float shiftMod,
                                          float pitchModSemitones) noexcept
{
    if (!params.enabled || table_ == nullptr || table_->numGrains() == 0 || sampleRate <= 0.0)
        return 0.0f;

    const float totalMidiNote = baseMidiNote
                              + static_cast<float>(params.octave * 12 + params.semi)
                              + (params.cent * 0.01f)
                              + pitchBendSemitones
                              + pitchModSemitones;

    const float clampedNote = std::clamp(totalMidiNote, -24.0f, 140.0f);
    const float freqHz = midiNoteToHz(clampedNote);
    const float phaseInc = static_cast<float>(freqHz / sampleRate);

    // Update grain traversal position from live Index changes + Motion
    const std::size_t nGrains = table_->numGrains();
    if (!hasStarted_)
        noteOn(params.index0to127, true);

    const float clampedIndex = std::clamp(params.index0to127, 0.0f, 127.0f);
    if (nGrains > 1)
    {
        const float maxIdx = static_cast<float>(nGrains - 1);
        const float indexDelta = ((clampedIndex - lastIndexParam_) / 127.0f) * maxIdx;
        lastIndexParam_ = clampedIndex;
        grainPos_ += indexDelta;

        const float effMotion = std::clamp(params.motion0to1 + motionMod, 0.0f, 1.0f);
        float motionSpeedMultiplier = 0.0f;
        if (effMotion > 0.002f)
        {
            if (effMotion <= 0.5f)
                motionSpeedMultiplier = std::pow(effMotion * 2.0f, 1.5f);
            else
                motionSpeedMultiplier = 1.0f + 7.0f * std::pow((effMotion - 0.5f) * 2.0f, 2.0f);
        }

        const float grainsPerSample = (table_->defaultMotionRateGrainsPerSec * motionSpeedMultiplier)
                                    / static_cast<float>(sampleRate);
        grainPos_ += motionDirection_ * grainsPerSample;

        if (table_->motionPattern == MotionPattern::Forward)
        {
            const float nFloat = static_cast<float>(nGrains);
            grainPos_ = std::fmod(grainPos_, nFloat);
            if (grainPos_ < 0.0f)
                grainPos_ += nFloat;
        }
        else // ForwardBackward
        {
            while (grainPos_ > maxIdx || grainPos_ < 0.0f)
            {
                if (grainPos_ > maxIdx)
                {
                    grainPos_ = maxIdx - (grainPos_ - maxIdx);
                    motionDirection_ = -1.0f;
                }
                else if (grainPos_ < 0.0f)
                {
                    grainPos_ = -grainPos_;
                    motionDirection_ = 1.0f;
                }
            }
        }
    }
    else
    {
        grainPos_ = 0.0f;
    }

    // Apply instantaneous modulation offset (Mod A / Mod Wheel) to readout position
    float readoutPos = grainPos_;
    if (nGrains > 1 && std::abs(indexMod) > 1e-6f)
    {
        const float maxIdx = static_cast<float>(nGrains - 1);
        readoutPos += (indexMod / 127.0f) * maxIdx;
        if (table_->motionPattern == MotionPattern::Forward)
        {
            const float nFloat = static_cast<float>(nGrains);
            readoutPos = std::fmod(readoutPos, nFloat);
            if (readoutPos < 0.0f)
                readoutPos += nFloat;
        }
        else
        {
            readoutPos = std::clamp(readoutPos, 0.0f, maxIdx);
        }
    }

    // Formant Shift (-2..+2 octaves) independent of fundamental pitch
    const float totalShift = std::clamp(params.shiftMinus1to1 + shiftMod, -1.0f, 1.0f);
    const float shiftRatio = std::pow(2.0f, totalShift * 2.0f);

    const float effectiveFreq = freqHz * std::max(1.0f, shiftRatio);
    const std::size_t mipLevel = Graintable::selectMipLevel(effectiveFreq, static_cast<float>(sampleRate));

    auto sampleTableWrapped = [this, mipLevel](float pos, float phase) noexcept -> float
    {
        if (table_->motionPattern == MotionPattern::Forward && table_->numGrains() > 1)
        {
            const std::size_t n = table_->numGrains();
            const float nFloat = static_cast<float>(n);
            float p = std::fmod(pos, nFloat);
            if (p < 0.0f)
                p += nFloat;
            const auto idxA = static_cast<std::size_t>(p) % n;
            const std::size_t idxB = (idxA + 1) % n;
            const float frac = p - std::floor(p);
            const float a = table_->grains[idxA].readSample(mipLevel, phase);
            if (frac <= 1e-6f)
                return a;
            const float b = table_->grains[idxB].readSample(mipLevel, phase);
            return a + frac * (b - a);
        }
        return table_->sampleAt(pos, mipLevel, phase);
    };

    const float psiA = wrap01(pitchPhase_ * shiftRatio);
    float sampleOut = 0.0f;

    if (std::abs(shiftRatio - 1.0f) < 1e-4f || pitchPhase_ >= kShiftCrossfadeWidth)
    {
        sampleOut = sampleTableWrapped(readoutPos, psiA);
    }
    else
    {
        const float psiPrev = wrap01((1.0f + pitchPhase_) * shiftRatio);
        const float t = pitchPhase_ / kShiftCrossfadeWidth;
        const float alpha = 0.5f * (1.0f - std::cos(static_cast<float>(kPi) * t));
        const float cur = sampleTableWrapped(readoutPos, psiA);
        const float prev = sampleTableWrapped(readoutPos, psiPrev);
        sampleOut = prev + alpha * (cur - prev);
    }

    pitchPhase_ = wrap01(pitchPhase_ + phaseInc);
    return sanitizeSample(sampleOut);
}

} // namespace graintable::dsp
