#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_graphics/juce_graphics.h>

#include <string>
#include <vector>

namespace graintable::analysis
{

struct WavFileInfo
{
    juce::File file;
    double sampleRate = 0.0;
    int bitDepth = 0;
    bool isFloatingPoint = false;
    int numChannels = 0;
    juce::int64 numSamples = 0;
    double durationSeconds = 0.0;

    double peakLinear = 0.0;
    double peakDbfs = -120.0;
    double rmsLinear = 0.0;
    double rmsDbfs = -120.0;
    double crestFactorDb = 0.0;
    double dcOffset = 0.0;

    juce::String formatSummary() const;
};

struct LoadedAudio
{
    WavFileInfo info;
    juce::AudioBuffer<float> stereoBuffer; // Always 2ch at original SR for lossless inspection
    std::vector<float> monoSamples;        // Mid mix (L+R)*0.5 at analysis SR (never alters source file)
    double analysisSampleRate = 48000.0;
};

struct AlignmentResult
{
    juce::int64 refOnsetSample = 0;
    juce::int64 recOnsetSample = 0;
    double refOnsetMs = 0.0;
    double recOnsetMs = 0.0;

    juce::int64 crossCorrOffsetSamples = 0; // positive => rec starts later than ref
    double latencyCompensationMs = 0.0;
    double peakCrossCorrelation = 0.0;

    double refDurationSec = 0.0;
    double recDurationSec = 0.0;
    double durationDiffSec = 0.0;

    double perceptualGainLinear = 1.0; // Gain applied to rec copy so RMS matches ref
    double perceptualGainDb = 0.0;

    std::vector<float> alignedRef;
    std::vector<float> alignedRecRaw;
    std::vector<float> alignedRecGainMatched;
};

struct HarmonicPartial
{
    int harmonicNumber = 1;
    double frequencyHz = 0.0;
    double magnitudeDb = -120.0; // Relative to fundamental H1 (dBc)
};

struct SpectralAnalysisResult
{
    int fftSize = 8192;
    double sampleRate = 48000.0;
    std::vector<float> frequenciesHz;
    std::vector<float> magnitudeDb;

    double fundamentalHz = 0.0;
    juce::String detectedNote;
    double centsDeviation = 0.0;
    double f0Confidence = 0.0;

    double spectralCentroidHz = 0.0;
    double spectralRolloff85Hz = 0.0;
    double spectralFlatness = 0.0;
    double transientFluxPeak = 0.0;
    int transientCount = 0;

    std::vector<HarmonicPartial> harmonics;

    // Spectrogram grid: numFrames x numFreqBins (linear FFT bins up to Nyquist)
    int stftFrames = 0;
    int stftBins = 0;
    double stftHopMs = 10.0;
    std::vector<float> spectrogramDb; // row-major [frame * stftBins + bin]
};

struct TemporalAnalysisResult
{
    double windowHopMs = 5.0;
    std::vector<float> timeSeconds;
    std::vector<float> envelopeLinear;
    std::vector<float> rmsWindowDb;

    double peakLinear = 0.0;
    double peakDbfs = -120.0;
    double rmsLinear = 0.0;
    double rmsDbfs = -120.0;

    // Empirical ADSR estimation
    double attackMs = 0.0;
    double decayMs = 0.0;
    double sustainLevelDb = -120.0;
    double releaseMs = 0.0;
};

struct DifferenceMetrics
{
    // Level / Volume differences (measured BEFORE perceptual gain matching)
    double rawRmsDiffDb = 0.0;
    double rawPeakDiffDb = 0.0;
    double rmsErrorRaw = 0.0;

    // Timbral / Spectral differences (measured AFTER perceptual gain matching)
    double logSpectralDistanceDb = 0.0;
    double spectralMagnitudeRmseDb = 0.0;
    double spectralCentroidDiffHz = 0.0;
    double spectralRolloffDiffHz = 0.0;
    double fundamentalDiffCents = 0.0;
    double harmonicCosineSimilarity = 0.0;
    double spectrogramDeltaDb = 0.0;

    // Temporal & Phase differences
    double latencyOffsetMs = 0.0;
    double durationDiffSec = 0.0;
    double attackDiffMs = 0.0;
    double decayDiffMs = 0.0;
    double sustainDiffDb = 0.0;
    double releaseDiffMs = 0.0;
    double envelopeCorrelation = 0.0;
    double waveformCorrelation = 0.0;
    double meanCoherentPhaseDiffDeg = 0.0;

    // Cancellation residue (ref_aligned - gain * rec_aligned)
    bool cancellationMeaningful = false;
    double cancellationResidueRmsDbfs = 0.0;
    double cancellationDepthDb = 0.0;
    double rmsErrorGainMatched = 0.0;
};

struct ComparisonSummary
{
    juce::String testName;
    juce::String parametersNotes;
    juce::String timestampIso;

    LoadedAudio reference;
    LoadedAudio recreation;
    AlignmentResult alignment;
    SpectralAnalysisResult refSpectrum;
    SpectralAnalysisResult recSpectrum;
    TemporalAnalysisResult refTemporal;
    TemporalAnalysisResult recTemporal;
    DifferenceMetrics differences;

    juce::StringArray observations;
    juce::StringArray recommendations;
    juce::StringArray generatedFiles;
};

class ReferenceAudioLab
{
public:
    static bool loadWavFile(const juce::File& file, LoadedAudio& outAudio, juce::String& outError);

    static AlignmentResult alignSignals(LoadedAudio& refAudio,
                                        LoadedAudio& recAudio,
                                        bool applyLoudnessMatch = true);

    static SpectralAnalysisResult analyzeSpectrum(const std::vector<float>& monoSignal,
                                                  double sampleRate,
                                                  int fftOrder = 13); // 2^13 = 8192

    static TemporalAnalysisResult analyzeTemporal(const std::vector<float>& monoSignal,
                                                  double sampleRate);

    static DifferenceMetrics computeDifferences(const LoadedAudio& refAudio,
                                                const LoadedAudio& recAudio,
                                                const AlignmentResult& align,
                                                const SpectralAnalysisResult& refSpec,
                                                const SpectralAnalysisResult& recSpec,
                                                const TemporalAnalysisResult& refTemp,
                                                const TemporalAnalysisResult& recTemp);

    static void buildInsights(ComparisonSummary& summary);

    static bool runComparison(const juce::File& refFile,
                              const juce::File& recFile,
                              const juce::File& reportsRootDir,
                              const juce::String& testName,
                              const juce::String& parametersNotes,
                              bool applyLoudnessMatch,
                              ComparisonSummary& outSummary,
                              juce::String& outError);

    static bool renderChartsAndWriteReport(const juce::File& reportsRootDir,
                                           ComparisonSummary& summary,
                                           juce::String& outError);
};

} // namespace graintable::analysis
