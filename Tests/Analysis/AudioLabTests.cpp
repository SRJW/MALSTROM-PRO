#include "Analysis/ReferenceAudioLab.h"

#include <cmath>
#include <iostream>
#include <vector>

using namespace graintable::analysis;

namespace
{

constexpr double kPi = 3.14159265358979323846;
int failures = 0;

void check(bool cond, const char* msg)
{
    if (!cond)
    {
        std::cerr << "[FAIL] " << msg << "\n";
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << msg << "\n";
    }
}

bool writeTestWav(const juce::File& file,
                  const juce::AudioBuffer<float>& buf,
                  double sampleRate,
                  int bitDepth)
{
    if (file.existsAsFile())
        file.deleteFile();
    auto stream = std::make_unique<juce::FileOutputStream>(file);
    if (!stream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream.get(), sampleRate, static_cast<unsigned int>(buf.getNumChannels()), bitDepth, {}, 0));
    if (writer == nullptr)
        return false;
    stream.release(); // owned by writer
    return writer->writeFromAudioSampleBuffer(buf, 0, buf.getNumSamples());
}

juce::AudioBuffer<float> makeSawBurst(int numSamples,
                                      int numChannels,
                                      double sampleRate,
                                      double freqHz,
                                      double ampLinear,
                                      int preSilenceSamples,
                                      bool lowpassSoft = false)
{
    juce::AudioBuffer<float> buf(numChannels, numSamples);
    buf.clear();

    const int harmonics = lowpassSoft ? 3 : 12;
    for (int i = preSilenceSamples; i < numSamples; ++i)
    {
        const double t = static_cast<double>(i - preSilenceSamples) / sampleRate;
        double env = 1.0;
        if (t < 0.025)
            env = t / 0.025; // 25 ms attack
        else if (t < 0.15)
            env = 1.0 - 0.35 * ((t - 0.025) / 0.125); // decay to 0.65 sustain
        else if (t > 0.70)
            env = std::max(0.0, 0.65 * (1.0 - (t - 0.70) / 0.25)); // 250 ms release
        else
            env = 0.65;

        double sample = 0.0;
        for (int h = 1; h <= harmonics; ++h)
            sample += (1.0 / static_cast<double>(h)) * std::sin(2.0 * kPi * freqHz * static_cast<double>(h) * t);
        sample *= 0.52 * env * ampLinear;

        for (int ch = 0; ch < numChannels; ++ch)
            buf.setSample(ch, i, static_cast<float>(sample));
    }
    return buf;
}

void testWavFormatsAndMetadata(const juce::File& tmpDir)
{
    const auto f16 = tmpDir.getChildFile("mono_16.wav");
    const auto f24 = tmpDir.getChildFile("stereo_24.wav");
    const auto f32 = tmpDir.getChildFile("stereo_32f.wav");

    const auto b16 = makeSawBurst(24000, 1, 48000.0, 220.0, 0.8, 0);
    const auto b24 = makeSawBurst(24000, 2, 44100.0, 220.0, 0.6, 0);
    const auto b32 = makeSawBurst(48000, 2, 48000.0, 220.0, 0.5, 0);

    check(writeTestWav(f16, b16, 48000.0, 16), "Write 16-bit mono WAV");
    check(writeTestWav(f24, b24, 44100.0, 24), "Write 24-bit stereo WAV");
    check(writeTestWav(f32, b32, 48000.0, 32), "Write 32-bit float stereo WAV");

    LoadedAudio l16, l24, l32;
    juce::String err;
    check(ReferenceAudioLab::loadWavFile(f16, l16, err) && l16.info.numChannels == 1 && l16.info.bitDepth == 16 && std::abs(l16.info.sampleRate - 48000.0) < 1.0,
          "Load and inspect 16-bit mono 48kHz WAV");
    check(ReferenceAudioLab::loadWavFile(f24, l24, err) && l24.info.numChannels == 2 && l24.info.bitDepth == 24 && std::abs(l24.info.sampleRate - 44100.0) < 1.0,
          "Load and inspect 24-bit stereo 44.1kHz WAV");
    check(ReferenceAudioLab::loadWavFile(f32, l32, err) && l32.info.numChannels == 2 && l32.info.bitDepth == 32 && l32.info.isFloatingPoint,
          "Load and inspect 32-bit float stereo 48kHz WAV");
}

void testAlignmentVolumeVsTimbreAndReporting(const juce::File& tmpDir)
{
    const auto reportsDir = tmpDir.getChildFile("Reports");
    const auto fRef = tmpDir.getChildFile("ref_220.wav");
    const auto fLevelShifted = tmpDir.getChildFile("rec_gain_latency.wav");
    const auto fLowpassTimbre = tmpDir.getChildFile("rec_timbre_diff.wav");

    // Reference: 220 Hz, 48 kHz, 1.0s, peak amplitude ~0.8, pre-silence 100 samples
    const auto bRef = makeSawBurst(48000, 2, 48000.0, 220.0, 0.8, 100, false);
    // Case A: identical timbre, -6 dB amplitude (0.4) + 700 samples latency (800 samples pre-silence)
    const auto bLat = makeSawBurst(48700, 2, 48000.0, 220.0, 0.4, 800, false);
    // Case B: timbral difference (only 3 harmonics vs 12 harmonics), matched level
    const auto bTimbre = makeSawBurst(48000, 2, 48000.0, 220.0, 0.85, 100, true);

    check(writeTestWav(fRef, bRef, 48000.0, 32), "Write calibration reference WAV");
    check(writeTestWav(fLevelShifted, bLat, 48000.0, 24), "Write latency + level shifted WAV");
    check(writeTestWav(fLowpassTimbre, bTimbre, 48000.0, 24), "Write timbral mismatch WAV");

    // Run Case A
    ComparisonSummary sumA;
    juce::String err;
    const bool okA = ReferenceAudioLab::runComparison(
        fRef, fLevelShifted, reportsDir, "CaseA_LevelAndLatency", "OscA Saw 220Hz -6dB +700smp", true, sumA, err);
    check(okA, "Run Case A full ReferenceAudioLab comparison");
    check(std::abs(sumA.refSpectrum.fundamentalHz - 220.0) < 2.0, "Case A detects 220 Hz fundamental via YIN");
    check(std::abs(sumA.differences.rawRmsDiffDb - (-6.02)) < 0.8, "Case A reports ~ -6 dB raw volume difference");
    check(sumA.differences.logSpectralDistanceDb < 0.5, "Case A isolates timbral LSD < 0.5 dB after gain match");
    check(sumA.differences.waveformCorrelation > 0.99, "Case A aligns shifted waveform to correlation > 0.99");
    check(sumA.differences.cancellationDepthDb > 35.0, "Case A achieves > 35 dB aligned cancellation depth");
    check(sumA.refTemporal.attackMs > 5.0 && sumA.refTemporal.attackMs < 50.0, "Case A extracts realistic ADSR Attack time");
    check(reportsDir.getChildFile("history.jsonl").existsAsFile(), "Report history.jsonl created");

    // Verify REPORT.md + 4 PNGs exist on disk
    int pngCount = 0;
    for (const auto& name : sumA.generatedFiles)
        if (name.endsWithIgnoreCase(".png"))
            ++pngCount;
    check(pngCount == 4, "All 4 diagnostic PNG charts generated");

    // Run Case B
    ComparisonSummary sumB;
    const bool okB = ReferenceAudioLab::runComparison(
        fRef, fLowpassTimbre, reportsDir, "CaseB_TimbralDifference", "Lowpass 3 harmonics vs 12 harmonics", true, sumB, err);
    check(okB, "Run Case B timbral comparison");
    check(sumB.differences.logSpectralDistanceDb > 3.0, "Case B flags timbral LSD > 3.0 dB");
    check(sumB.differences.spectralCentroidDiffHz < -150.0, "Case B flags darker spectral centroid in recreation");
}

} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const auto tmpDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("graintable_audiolab_tests");
    tmpDir.deleteRecursively();
    tmpDir.createDirectory();

    testWavFormatsAndMetadata(tmpDir);
    testAlignmentVolumeVsTimbreAndReporting(tmpDir);

    tmpDir.deleteRecursively();

    if (failures == 0)
    {
        std::cout << "\nALL AUDIO LAB TESTS PASSED.\n";
        return 0;
    }
    std::cerr << "\nAUDIO LAB TESTS FAILED (" << failures << " failures).\n";
    return 1;
}
