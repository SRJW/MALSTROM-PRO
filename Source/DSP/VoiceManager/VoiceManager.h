#pragma once

#include "DSP/GraintableEngine/GraintableLibrary.h"
#include "DSP/Modulators/Modulator.h"
#include "DSP/VoiceManager/SynthVoice.h"

#include <array>
#include <cstdint>

namespace graintable::dsp
{

class VoiceManager
{
public:
    static constexpr std::size_t kMaxVoices = 16;

    VoiceManager();

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    void noteOn(int midiNote, float velocity0to1, const SynthEngineParams& params) noexcept;
    void noteOff(int midiNote, const SynthEngineParams& params) noexcept;
    void allNotesOff() noexcept;

    void renderBlock(float* outLeft,
                     float* outRight,
                     int numSamples,
                     const SynthEngineParams& params,
                     const HostTempoInfo& tempoInfo = {}) noexcept;

    [[nodiscard]] const GraintableLibrary& getLibrary() const noexcept { return library_; }
    [[nodiscard]] int getActiveVoiceCount() const noexcept;
    void getLatestGrainPositions(float& outPosA, float& outPosB) const noexcept;

private:
    SynthVoice* findVoiceForNewNote(int midiNote, int maxPolyphony) noexcept;
    void pushHeldNote(int midiNote, float velocity) noexcept;
    void removeHeldNote(int midiNote) noexcept;

    GraintableLibrary library_;
    std::array<SynthVoice, kMaxVoices> voices_;
    Modulator globalModA_;
    Modulator globalModB_;

    double sampleRate_ = 44100.0;
    std::uint64_t ageCounter_ = 0;
    float lastPlayedNote_ = -1.0f;

    struct HeldNote
    {
        int midiNote = -1;
        float velocity = 0.0f;
    };
    std::array<HeldNote, 32> heldNoteStack_ {};
    std::size_t heldNoteCount_ = 0;
};

} // namespace graintable::dsp
