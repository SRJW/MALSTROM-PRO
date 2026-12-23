#include "DSP/VoiceManager/VoiceManager.h"
#include "Utilities/DSPMath.h"

#include <algorithm>
#include <limits>

namespace graintable::dsp
{

VoiceManager::VoiceManager() = default;

void VoiceManager::prepare(double sampleRate) noexcept
{
    sampleRate_ = std::max(8000.0, sampleRate);
    globalModA_.prepare(sampleRate_);
    globalModB_.prepare(sampleRate_);
    for (auto& voice : voices_)
        voice.prepare(sampleRate_);
}

void VoiceManager::reset() noexcept
{
    globalModA_.reset();
    globalModB_.reset();
    for (auto& voice : voices_)
        voice.reset();
    ageCounter_ = 0;
    lastPlayedNote_ = -1.0f;
    heldNoteCount_ = 0;
}

void VoiceManager::pushHeldNote(int midiNote, float velocity) noexcept
{
    removeHeldNote(midiNote);
    if (heldNoteCount_ < heldNoteStack_.size())
    {
        heldNoteStack_[heldNoteCount_++] = { midiNote, velocity };
    }
    else
    {
        for (std::size_t i = 1; i < heldNoteStack_.size(); ++i)
            heldNoteStack_[i - 1] = heldNoteStack_[i];
        heldNoteStack_.back() = { midiNote, velocity };
    }
}

void VoiceManager::removeHeldNote(int midiNote) noexcept
{
    for (std::size_t i = 0; i < heldNoteCount_; ++i)
    {
        if (heldNoteStack_[i].midiNote == midiNote)
        {
            for (std::size_t j = i + 1; j < heldNoteCount_; ++j)
                heldNoteStack_[j - 1] = heldNoteStack_[j];
            --heldNoteCount_;
            return;
        }
    }
}

void VoiceManager::noteOn(int midiNote, float velocity0to1, const SynthEngineParams& params) noexcept
{
    const auto* tableA = &library_.getTable(static_cast<std::size_t>(std::max(0, params.tableIndexA)));
    const auto* tableB = &library_.getTable(static_cast<std::size_t>(std::max(0, params.tableIndexB)));
    const int maxPoly = std::clamp(params.polyphony, 1, static_cast<int>(kMaxVoices));

    const bool hadHeldNotes = (heldNoteCount_ > 0);
    pushHeldNote(midiNote, velocity0to1);

    if (params.legato && hadHeldNotes)
    {
        SynthVoice* heldVoice = nullptr;
        std::uint64_t newestAge = 0;
        for (int i = 0; i < maxPoly; ++i)
        {
            if (voices_[i].isActive() && voices_[i].isHeld() && voices_[i].getAge() >= newestAge)
            {
                newestAge = voices_[i].getAge();
                heldVoice = &voices_[i];
            }
        }
        if (heldVoice != nullptr)
        {
            heldVoice->glideToNote(midiNote, velocity0to1, ++ageCounter_);
            lastPlayedNote_ = static_cast<float>(midiNote);
            return;
        }
    }

    if (maxPoly == 1)
    {
        auto& v = voices_[0];
        const float glideFrom = (params.portamentoSec > 0.0005f && v.isActive())
            ? v.getCurrentPortamentoNote()
            : -1.0f;
        const bool retrigger = !(params.legato && v.isHeld());
        v.startNote(midiNote, velocity0to1, ++ageCounter_, tableA, tableB, params, retrigger, glideFrom);
        lastPlayedNote_ = static_cast<float>(midiNote);
        return;
    }

    SynthVoice* target = findVoiceForNewNote(midiNote, maxPoly);
    const float glideFrom = (params.portamentoSec > 0.0005f && lastPlayedNote_ >= 0.0f)
        ? lastPlayedNote_
        : -1.0f;

    target->startNote(midiNote, velocity0to1, ++ageCounter_, tableA, tableB, params, true, glideFrom);
    lastPlayedNote_ = static_cast<float>(midiNote);
}

void VoiceManager::noteOff(int midiNote, const SynthEngineParams& params) noexcept
{
    removeHeldNote(midiNote);

    const int maxPoly = std::clamp(params.polyphony, 1, static_cast<int>(kMaxVoices));

    if ((params.legato || maxPoly == 1) && heldNoteCount_ > 0)
    {
        const auto& prev = heldNoteStack_[heldNoteCount_ - 1];
        for (int i = 0; i < maxPoly; ++i)
        {
            if (voices_[i].isActive() && voices_[i].isHeld() && voices_[i].getMidiNote() == midiNote)
            {
                voices_[i].glideToNote(prev.midiNote, prev.velocity, ++ageCounter_);
                lastPlayedNote_ = static_cast<float>(prev.midiNote);
                return;
            }
        }
    }

    for (auto& voice : voices_)
    {
        if (voice.isActive() && voice.isHeld() && voice.getMidiNote() == midiNote)
            voice.stopNote();
    }
}

void VoiceManager::allNotesOff() noexcept
{
    heldNoteCount_ = 0;
    for (auto& voice : voices_)
    {
        if (voice.isActive())
            voice.stopNote();
    }
}

SynthVoice* VoiceManager::findVoiceForNewNote(int midiNote, int maxPolyphony) noexcept
{
    for (int i = 0; i < maxPolyphony; ++i)
    {
        if (!voices_[i].isActive())
            return &voices_[i];
    }

    for (int i = 0; i < maxPolyphony; ++i)
    {
        if (voices_[i].getMidiNote() == midiNote)
            return &voices_[i];
    }

    SynthVoice* stealReleasing = nullptr;
    float lowestEnv = std::numeric_limits<float>::max();
    for (int i = 0; i < maxPolyphony; ++i)
    {
        if (voices_[i].isReleasing())
        {
            const float env = voices_[i].getEnvelopeLevel();
            if (env < lowestEnv)
            {
                lowestEnv = env;
                stealReleasing = &voices_[i];
            }
        }
    }
    if (stealReleasing != nullptr)
        return stealReleasing;

    SynthVoice* oldest = &voices_[0];
    for (int i = 1; i < maxPolyphony; ++i)
    {
        if (voices_[i].getAge() < oldest->getAge())
            oldest = &voices_[i];
    }
    return oldest;
}

void VoiceManager::renderBlock(float* outLeft,
                               float* outRight,
                               int numSamples,
                               const SynthEngineParams& params,
                               const HostTempoInfo& tempoInfo) noexcept
{
    const auto* tableA = &library_.getTable(static_cast<std::size_t>(std::max(0, params.tableIndexA)));
    const auto* tableB = &library_.getTable(static_cast<std::size_t>(std::max(0, params.tableIndexB)));

    for (auto& voice : voices_)
    {
        if (voice.isActive())
            voice.updateTables(tableA, tableB);
    }

    const float masterGain = std::clamp(params.masterVolume, 0.0f, 1.5f) * 0.65f;
    const double beatsPerSample = std::clamp(tempoInfo.bpm, 20.0, 400.0) / (60.0 * sampleRate_);

    for (int s = 0; s < numSamples; ++s)
    {
        const double offsetPPQ = static_cast<double>(s) * beatsPerSample;
        const float globalModB = (!params.modB.oneShot)
            ? globalModB_.processSample(params.modB, tempoInfo, offsetPPQ) : 0.0f;
        const float globalModA = (!params.modA.oneShot)
            ? globalModA_.processSample(params.modA, tempoInfo, offsetPPQ) : 0.0f;

        float sumL = 0.0f;
        float sumR = 0.0f;

        for (auto& voice : voices_)
        {
            if (voice.isActive())
            {
                float vL = 0.0f;
                float vR = 0.0f;
                voice.processSample(params, tempoInfo, offsetPPQ, globalModA, globalModB, vL, vR);
                sumL += vL;
                sumR += vR;
            }
        }

        outLeft[s] = softLimit(sumL * masterGain);
        outRight[s] = softLimit(sumR * masterGain);
    }
}

int VoiceManager::getActiveVoiceCount() const noexcept
{
    int count = 0;
    for (const auto& voice : voices_)
    {
        if (voice.isActive())
            ++count;
    }
    return count;
}

void VoiceManager::getLatestGrainPositions(float& outPosA, float& outPosB) const noexcept
{
    const SynthVoice* newest = nullptr;
    std::uint64_t maxAge = 0;
    for (const auto& voice : voices_)
    {
        if (voice.isActive() && voice.getAge() >= maxAge)
        {
            maxAge = voice.getAge();
            newest = &voice;
        }
    }
    if (newest != nullptr)
    {
        outPosA = newest->getOscAGrainPosition();
        outPosB = newest->getOscBGrainPosition();
    }
    else
    {
        outPosA = 0.0f;
        outPosB = 0.0f;
    }
}

} // namespace graintable::dsp
