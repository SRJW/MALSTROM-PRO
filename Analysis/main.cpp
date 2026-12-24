#include "Analysis/ReferenceAudioLab.h"

#include <iostream>

namespace
{

void printUsage()
{
    std::cout << "Antigravity Reference Audio Laboratory (Independent Offline Analyzer)\n"
              << "Usage:\n"
              << "  ReferenceAudioLab --ref <reference.wav> --rec <recreation.wav>\n"
              << "                    [--out <reports_dir>] [--name <label>] [--params <notes>] [--no-gain-match]\n";
}

} // namespace

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::File refFile;
    juce::File recFile;
    juce::File outDir = juce::File::getCurrentWorkingDirectory().getChildFile("Analysis/Reports");
    juce::String testName;
    juce::String paramsNotes;
    bool applyGainMatch = true;

    for (int i = 1; i < argc; ++i)
    {
        const juce::String arg(argv[i]);
        if (arg == "--ref" && i + 1 < argc)
            refFile = juce::File::getCurrentWorkingDirectory().getChildFile(argv[++i]);
        else if (arg == "--rec" && i + 1 < argc)
            recFile = juce::File::getCurrentWorkingDirectory().getChildFile(argv[++i]);
        else if (arg == "--out" && i + 1 < argc)
            outDir = juce::File::getCurrentWorkingDirectory().getChildFile(argv[++i]);
        else if (arg == "--name" && i + 1 < argc)
            testName = argv[++i];
        else if (arg == "--params" && i + 1 < argc)
            paramsNotes = argv[++i];
        else if (arg == "--no-gain-match")
            applyGainMatch = false;
        else if (arg == "--help" || arg == "-h")
        {
            printUsage();
            return 0;
        }
    }

    if (refFile == juce::File() || recFile == juce::File())
    {
        printUsage();
        return 1;
    }

    graintable::analysis::ComparisonSummary summary;
    juce::String err;
    if (!graintable::analysis::ReferenceAudioLab::runComparison(
            refFile, recFile, outDir, testName, paramsNotes, applyGainMatch, summary, err))
    {
        std::cerr << "[ReferenceAudioLab ERROR] " << err << "\n";
        return 2;
    }

    std::cout << "=== Reference Audio Laboratory Summary ===\n"
              << "Reference : " << summary.reference.info.formatSummary() << "\n"
              << "Recreation: " << summary.recreation.info.formatSummary() << "\n"
              << "Latency Offset   : " << summary.differences.latencyOffsetMs << " ms\n"
              << "Raw RMS Diff     : " << summary.differences.rawRmsDiffDb << " dB\n"
              << "LSD (Timbral)    : " << summary.differences.logSpectralDistanceDb << " dB\n"
              << "Harmonic Cosine  : " << summary.differences.harmonicCosineSimilarity << "\n"
              << "Envelope Corr    : " << summary.differences.envelopeCorrelation << "\n"
              << "Waveform Corr    : " << summary.differences.waveformCorrelation << "\n"
              << "Cancellation dB  : " << summary.differences.cancellationDepthDb << " dB\n"
              << "Report Directory : " << outDir.getFullPathName() << "\n";

    return 0;
}
