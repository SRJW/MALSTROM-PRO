#include "Analysis/ReferenceAudioLab.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <numeric>
#include <sstream>

namespace graintable::analysis
{

namespace
{

constexpr double kPi = 3.14159265358979323846;

inline double linearToDb(double lin, double floorDb = -120.0) noexcept
{
    if (lin <= 1.0e-12)
        return floorDb;
    return std::max(floorDb, 20.0 * std::log10(lin));
}

inline double dbToLinear(double db) noexcept
{
    return std::pow(10.0, db / 20.0);
}

juce::String formatMidiNoteAndCents(double freqHz, double& outCents)
{
    if (freqHz <= 8.0)
    {
        outCents = 0.0;
        return "--";
    }
    const double midiFloat = 69.0 + 12.0 * std::log2(freqHz / 440.0);
    const int midiNearest = static_cast<int>(std::lround(midiFloat));
    outCents = (midiFloat - static_cast<double>(midiNearest)) * 100.0;

    static constexpr const char* kNotes[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int noteIdx = ((midiNearest % 12) + 12) % 12;
    const int octave = (midiNearest / 12) - 1;
    return juce::String(kNotes[noteIdx]) + juce::String(octave);
}

std::vector<float> resampleMono(const std::vector<float>& src, double srcSr, double dstSr)
{
    if (src.empty() || std::abs(srcSr - dstSr) < 0.5)
        return src;

    const double ratio = srcSr / dstSr;
    const int outCount = std::max(1, static_cast<int>(std::floor(static_cast<double>(src.size()) / ratio)));
    std::vector<float> dst(static_cast<std::size_t>(outCount), 0.0f);
    juce::LagrangeInterpolator interp;
    interp.reset();
    interp.process(ratio, src.data(), dst.data(), outCount);
    return dst;
}

juce::int64 detectSignalOnsetSample(const std::vector<float>& mono, double sampleRate)
{
    if (mono.empty())
        return 0;

    float maxAbs = 0.0f;
    for (float s : mono)
        maxAbs = std::max(maxAbs, std::abs(s));

    if (maxAbs < 1.0e-7f)
        return 0;

    // 1 ms RMS energy crossing -42 dB relative to peak, then refined back to first sample > -54 dB
    const int winSamples = std::max(1, static_cast<int>(std::lround(sampleRate * 0.001)));
    const float energyThresh = maxAbs * 0.008f; // ~ -42 dB
    const float fineThresh = maxAbs * 0.002f;   // ~ -54 dB

    juce::int64 coarseOnset = 0;
    bool found = false;
    for (std::size_t i = 0; i < mono.size(); i += static_cast<std::size_t>(winSamples))
    {
        const std::size_t end = std::min(mono.size(), i + static_cast<std::size_t>(winSamples));
        double sq = 0.0;
        for (std::size_t j = i; j < end; ++j)
            sq += static_cast<double>(mono[j]) * static_cast<double>(mono[j]);
        const double rms = std::sqrt(sq / static_cast<double>(end - i));
        if (rms >= energyThresh)
        {
            coarseOnset = static_cast<juce::int64>(i);
            found = true;
            break;
        }
    }

    if (!found)
        return 0;

    const juce::int64 lookback = std::max<juce::int64>(0, coarseOnset - static_cast<juce::int64>(winSamples * 2));
    for (juce::int64 i = lookback; i < coarseOnset + winSamples && i < static_cast<juce::int64>(mono.size()); ++i)
    {
        if (std::abs(mono[static_cast<std::size_t>(i)]) >= fineThresh)
            return i;
    }
    return coarseOnset;
}

double estimateFundamentalYin(const float* buf, int n, double sampleRate, double& outConfidence)
{
    outConfidence = 0.0;
    if (n < 512)
        return 0.0;

    const int halfN = std::min(n / 2, static_cast<int>(sampleRate / 28.0)); // down to ~28 Hz
    const int minLag = std::max(4, static_cast<int>(sampleRate / 2400.0));    // up to 2.4 kHz
    if (halfN <= minLag + 4)
        return 0.0;

    std::vector<double> diff(static_cast<std::size_t>(halfN), 0.0);
    std::vector<double> cmnd(static_cast<std::size_t>(halfN), 1.0);

    double runningSum = 0.0;
    for (int tau = 1; tau < halfN; ++tau)
    {
        double sum = 0.0;
        for (int j = 0; j < halfN; ++j)
        {
            const double d = static_cast<double>(buf[j]) - static_cast<double>(buf[j + tau]);
            sum += d * d;
        }
        diff[static_cast<std::size_t>(tau)] = sum;
        runningSum += sum;
        cmnd[static_cast<std::size_t>(tau)] = (runningSum > 1.0e-12)
            ? (sum * static_cast<double>(tau) / runningSum)
            : 1.0;
    }

    int bestTau = -1;
    double bestVal = 10.0;
    constexpr double kYinThresh = 0.18;
    for (int tau = minLag; tau < halfN - 1; ++tau)
    {
        const double v = cmnd[static_cast<std::size_t>(tau)];
        if (v < kYinThresh)
        {
            while (tau + 1 < halfN - 1 && cmnd[static_cast<std::size_t>(tau + 1)] < cmnd[static_cast<std::size_t>(tau)])
                ++tau;
            bestTau = tau;
            bestVal = cmnd[static_cast<std::size_t>(tau)];
            break;
        }
        if (v < bestVal)
        {
            bestVal = v;
            bestTau = tau;
        }
    }

    if (bestTau <= 1 || bestTau >= halfN - 1)
        return 0.0;

    // Parabolic interpolation around bestTau
    const double s0 = cmnd[static_cast<std::size_t>(bestTau - 1)];
    const double s1 = cmnd[static_cast<std::size_t>(bestTau)];
    const double s2 = cmnd[static_cast<std::size_t>(bestTau + 1)];
    const double denom = 2.0 * (2.0 * s1 - s2 - s0);
    double betterTau = static_cast<double>(bestTau);
    if (std::abs(denom) > 1.0e-12)
        betterTau += std::clamp((s2 - s0) / denom, -0.5, 0.5);

    outConfidence = std::clamp(1.0 - bestVal, 0.0, 1.0);
    return sampleRate / std::max(1.0, betterTau);
}

std::vector<std::pair<double, double>> computeAvgComplexSpectrum(const std::vector<float>& mono,
                                                                 double sampleRate,
                                                                 int fftOrder,
                                                                 double& outFluxPeak,
                                                                 int& outTransientCount,
                                                                 std::vector<float>& outStftDb,
                                                                 int& outFrames,
                                                                 int& outStftBins,
                                                                 double& outHopMs)
{
    juce::ignoreUnused(sampleRate);
    const int fftSize = 1 << fftOrder;
    const int numBins = fftSize / 2 + 1;
    const int hop = fftSize / 4;
    outHopMs = (static_cast<double>(hop) / std::max(1.0, sampleRate)) * 1000.0;

    // Smaller 1024-pt STFT for smooth spectrogram time-resolution (~21 ms @ 48k, 10 ms hop)
    constexpr int kStftOrder = 10;
    constexpr int kStftSize = 1 << kStftOrder;
    constexpr int kStftBins = kStftSize / 2 + 1;
    const int stftHop = kStftSize / 2;
    outHopMs = (static_cast<double>(stftHop) / std::max(1.0, sampleRate)) * 1000.0;
    outStftBins = kStftBins;

    // 1. Long-window high-resolution FFT spectrum + phase accumulation
    std::vector<double> magSqAcc(static_cast<std::size_t>(numBins), 0.0);
    std::vector<double> reAcc(static_cast<std::size_t>(numBins), 0.0);
    std::vector<double> imAcc(static_cast<std::size_t>(numBins), 0.0);

    std::vector<float> hann(static_cast<std::size_t>(fftSize), 0.0f);
    for (int i = 0; i < fftSize; ++i)
        hann[static_cast<std::size_t>(i)] = static_cast<float>(0.5 * (1.0 - std::cos(2.0 * kPi * i / (fftSize - 1))));

    juce::dsp::FFT fft(fftOrder);
    std::vector<float> work(static_cast<std::size_t>(fftSize * 2), 0.0f);

    int frameCount = 0;
    const int totalSamples = static_cast<int>(mono.size());
    for (int pos = 0; pos == 0 || pos + fftSize <= totalSamples; pos += hop)
    {
        std::fill(work.begin(), work.end(), 0.0f);
        const int copyLen = std::min(fftSize, std::max(0, totalSamples - pos));
        for (int i = 0; i < copyLen; ++i)
            work[static_cast<std::size_t>(i)] = mono[static_cast<std::size_t>(pos + i)] * hann[static_cast<std::size_t>(i)];

        fft.performRealOnlyForwardTransform(work.data(), true);

        const double scale = 2.0 / (static_cast<double>(fftSize) * 0.5);
        for (int k = 0; k < numBins; ++k)
        {
            const double re = static_cast<double>(work[static_cast<std::size_t>(k * 2)]) * scale;
            const double im = static_cast<double>(work[static_cast<std::size_t>(k * 2 + 1)]) * scale;
            magSqAcc[static_cast<std::size_t>(k)] += re * re + im * im;
            if (frameCount == 0) // First aligned frame carries deterministic onset phase
            {
                reAcc[static_cast<std::size_t>(k)] = re;
                imAcc[static_cast<std::size_t>(k)] = im;
            }
        }
        ++frameCount;
        if (pos + fftSize >= totalSamples)
            break;
    }

    const double invFrames = 1.0 / static_cast<double>(std::max(1, frameCount));
    std::vector<std::pair<double, double>> spectrum(static_cast<std::size_t>(numBins));
    for (int k = 0; k < numBins; ++k)
    {
        const double rmsMag = std::sqrt(magSqAcc[static_cast<std::size_t>(k)] * invFrames);
        const double phase = std::atan2(imAcc[static_cast<std::size_t>(k)], reAcc[static_cast<std::size_t>(k)]);
        spectrum[static_cast<std::size_t>(k)] = { rmsMag, phase };
    }

    // 2. STFT Spectrogram + Spectral Flux transient analysis
    std::vector<float> stftHann(static_cast<std::size_t>(kStftSize), 0.0f);
    for (int i = 0; i < kStftSize; ++i)
        stftHann[static_cast<std::size_t>(i)] = static_cast<float>(0.5 * (1.0 - std::cos(2.0 * kPi * i / (kStftSize - 1))));

    juce::dsp::FFT stftFft(kStftOrder);
    std::vector<float> stftWork(static_cast<std::size_t>(kStftSize * 2), 0.0f);
    std::vector<float> prevMag(static_cast<std::size_t>(kStftBins), 0.0f);
    std::vector<double> fluxSeries;

    outStftDb.clear();
    outFrames = 0;
    const double stftScale = 2.0 / (static_cast<double>(kStftSize) * 0.5);

    for (int pos = 0; pos == 0 || pos + kStftSize <= totalSamples; pos += stftHop)
    {
        std::fill(stftWork.begin(), stftWork.end(), 0.0f);
        const int copyLen = std::min(kStftSize, std::max(0, totalSamples - pos));
        for (int i = 0; i < copyLen; ++i)
            stftWork[static_cast<std::size_t>(i)] = mono[static_cast<std::size_t>(pos + i)] * stftHann[static_cast<std::size_t>(i)];

        stftFft.performRealOnlyForwardTransform(stftWork.data(), true);

        double flux = 0.0;
        for (int k = 0; k < kStftBins; ++k)
        {
            const float re = stftWork[static_cast<std::size_t>(k * 2)] * static_cast<float>(stftScale);
            const float im = stftWork[static_cast<std::size_t>(k * 2 + 1)] * static_cast<float>(stftScale);
            const float mag = std::hypot(re, im);
            outStftDb.push_back(static_cast<float>(linearToDb(mag, -100.0)));
            const float delta = mag - prevMag[static_cast<std::size_t>(k)];
            if (delta > 0.0f)
                flux += static_cast<double>(delta);
            prevMag[static_cast<std::size_t>(k)] = mag;
        }
        fluxSeries.push_back(flux);
        ++outFrames;
        if (pos + kStftSize >= totalSamples)
            break;
    }

    outFluxPeak = 0.0;
    double fluxMean = 0.0;
    for (double f : fluxSeries)
    {
        outFluxPeak = std::max(outFluxPeak, f);
        fluxMean += f;
    }
    fluxMean /= static_cast<double>(std::max<std::size_t>(1, fluxSeries.size()));
    const double fluxThresh = std::max(fluxMean * 2.5, outFluxPeak * 0.28);
    outTransientCount = 0;
    for (std::size_t i = 1; i + 1 < fluxSeries.size(); ++i)
    {
        if (fluxSeries[i] >= fluxThresh && fluxSeries[i] > fluxSeries[i - 1] && fluxSeries[i] >= fluxSeries[i + 1])
            ++outTransientCount;
    }

    return spectrum;
}

double computeMeanCoherentPhaseDiffDeg(const std::vector<float>& refSig,
                                       const std::vector<float>& recSig,
                                       double sampleRate)
{
    constexpr int kOrder = 12;
    constexpr int kSize = 1 << kOrder;
    constexpr int kBins = kSize / 2 + 1;
    if (refSig.empty() || recSig.empty())
        return 0.0;

    std::vector<float> win(kSize, 0.0f);
    for (int i = 0; i < kSize; ++i)
        win[static_cast<std::size_t>(i)] = static_cast<float>(0.5 * (1.0 - std::cos(2.0 * kPi * i / (kSize - 1))));

    // Analyze centered active segment (skip initial 5 ms, evaluate first steady window)
    const int startIdx = std::min<int>(static_cast<int>(sampleRate * 0.005),
                                       std::max<int>(0, static_cast<int>(std::min(refSig.size(), recSig.size())) - kSize));

    std::vector<float> a(kSize * 2, 0.0f), b(kSize * 2, 0.0f);
    for (int i = 0; i < kSize; ++i)
    {
        const int idx = startIdx + i;
        if (idx < static_cast<int>(refSig.size()))
            a[static_cast<std::size_t>(i)] = refSig[static_cast<std::size_t>(idx)] * win[static_cast<std::size_t>(i)];
        if (idx < static_cast<int>(recSig.size()))
            b[static_cast<std::size_t>(i)] = recSig[static_cast<std::size_t>(idx)] * win[static_cast<std::size_t>(i)];
    }

    juce::dsp::FFT fft(kOrder);
    fft.performRealOnlyForwardTransform(a.data(), true);
    fft.performRealOnlyForwardTransform(b.data(), true);

    double maxMag = 0.0;
    std::vector<double> mags(kBins, 0.0);
    for (int k = 1; k < kBins; ++k)
    {
        const double ma = std::hypot(a[static_cast<std::size_t>(2 * k)], a[static_cast<std::size_t>(2 * k + 1)]);
        const double mb = std::hypot(b[static_cast<std::size_t>(2 * k)], b[static_cast<std::size_t>(2 * k + 1)]);
        mags[static_cast<std::size_t>(k)] = std::sqrt(ma * mb);
        maxMag = std::max(maxMag, mags[static_cast<std::size_t>(k)]);
    }

    if (maxMag < 1.0e-9)
        return 0.0;

    double wSum = 0.0;
    double errSum = 0.0;
    for (int k = 1; k < kBins; ++k)
    {
        if (mags[static_cast<std::size_t>(k)] < maxMag * 0.05) // -26 dB active harmonics only
            continue;
        const double pa = std::atan2(a[static_cast<std::size_t>(2 * k + 1)], a[static_cast<std::size_t>(2 * k)]);
        const double pb = std::atan2(b[static_cast<std::size_t>(2 * k + 1)], b[static_cast<std::size_t>(2 * k)]);
        double dp = std::abs(pa - pb);
        if (dp > kPi)
            dp = 2.0 * kPi - dp;
        const double deg = dp * (180.0 / kPi);
        errSum += deg * mags[static_cast<std::size_t>(k)];
        wSum += mags[static_cast<std::size_t>(k)];
    }

    return (wSum > 0.0) ? (errSum / wSum) : 0.0;
}

double computePearsonCorrelation(const float* x, const float* y, std::size_t n)
{
    if (n < 2)
        return 0.0;

    double mx = 0.0, my = 0.0;
    for (std::size_t i = 0; i < n; ++i)
    {
        mx += static_cast<double>(x[i]);
        my += static_cast<double>(y[i]);
    }
    mx /= static_cast<double>(n);
    my /= static_cast<double>(n);

    double cov = 0.0, vx = 0.0, vy = 0.0;
    for (std::size_t i = 0; i < n; ++i)
    {
        const double dx = static_cast<double>(x[i]) - mx;
        const double dy = static_cast<double>(y[i]) - my;
        cov += dx * dy;
        vx += dx * dx;
        vy += dy * dy;
    }
    const double denom = std::sqrt(vx * vy);
    return (denom > 1.0e-12) ? std::clamp(cov / denom, -1.0, 1.0) : 0.0;
}

juce::Colour spectrogramColor(float norm01)
{
    norm01 = std::clamp(norm01, 0.0f, 1.0f);
    if (norm01 < 0.33f)
    {
        const float t = norm01 / 0.33f;
        return juce::Colour::fromFloatRGBA(0.05f, 0.08f + 0.25f * t, 0.14f + 0.25f * t, 1.0f);
    }
    if (norm01 < 0.70f)
    {
        const float t = (norm01 - 0.33f) / 0.37f;
        return juce::Colour::fromFloatRGBA(0.05f + 0.65f * t, 0.33f + 0.50f * t, 0.39f - 0.25f * t, 1.0f);
    }
    const float t = (norm01 - 0.70f) / 0.30f;
    return juce::Colour::fromFloatRGBA(0.70f + 0.30f * t, 0.83f + 0.14f * t, 0.14f + 0.55f * t, 1.0f);
}

bool saveImagePng(const juce::Image& img, const juce::File& target)
{
    if (target.existsAsFile())
        target.deleteFile();
    juce::FileOutputStream stream(target);
    if (!stream.openedOk())
        return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream(img, stream);
}

juce::String jsonEscape(const juce::String& s)
{
    return s.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n").replace("\r", "");
}

} // namespace

juce::String WavFileInfo::formatSummary() const
{
    return juce::String::formatted("%d-ch | %.0f Hz | %d-bit %s | %.3f s | Peak %.2f dBFS | RMS %.2f dBFS",
                                   numChannels,
                                   sampleRate,
                                   bitDepth,
                                   isFloatingPoint ? "float" : "PCM",
                                   durationSeconds,
                                   peakDbfs,
                                   rmsDbfs);
}

bool ReferenceAudioLab::loadWavFile(const juce::File& file, LoadedAudio& outAudio, juce::String& outError)
{
    outError.clear();
    if (!file.existsAsFile())
    {
        outError = "Audio file does not exist: " + file.getFullPathName();
        return false;
    }

    // Verify RIFF/WAVE header without mutating the source file
    {
        juce::FileInputStream fis(file);
        if (!fis.openedOk())
        {
            outError = "Cannot open file for reading: " + file.getFullPathName();
            return false;
        }
        char header[12] {};
        if (fis.read(header, 12) != 12
            || std::string(header, 4) != "RIFF"
            || std::string(header + 8, 4) != "WAVE")
        {
            outError = "File is not a valid RIFF/WAVE container: " + file.getFileName();
            return false;
        }
    }

    juce::AudioFormatManager mgr;
    mgr.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(mgr.createReaderFor(file));
    if (reader == nullptr)
    {
        outError = "Unsupported or corrupted WAV encoding: " + file.getFileName();
        return false;
    }

    if (reader->numChannels < 1 || reader->numChannels > 2)
    {
        outError = "Expected mono (1ch) or stereo (2ch) WAV, got " + juce::String(static_cast<int>(reader->numChannels)) + " channels.";
        return false;
    }

    const int bits = static_cast<int>(reader->bitsPerSample);
    const bool validDepth = (bits == 16 || bits == 24 || bits == 32);
    if (!validDepth)
    {
        outError = "Unsupported WAV bit depth (" + juce::String(bits) + "-bit). Supported: 16-bit PCM, 24-bit PCM, 32-bit float.";
        return false;
    }

    const int numSamples = static_cast<int>(reader->lengthInSamples);
    if (numSamples <= 0 || reader->sampleRate <= 0.0)
    {
        outError = "Empty WAV stream: " + file.getFileName();
        return false;
    }

    juce::AudioBuffer<float> rawBuf(static_cast<int>(reader->numChannels), numSamples);
    if (!reader->read(&rawBuf, 0, numSamples, 0, true, reader->numChannels > 1))
    {
        outError = "Failed reading samples from WAV: " + file.getFileName();
        return false;
    }

    WavFileInfo info;
    info.file = file;
    info.sampleRate = reader->sampleRate;
    info.bitDepth = bits;
    info.isFloatingPoint = reader->usesFloatingPointData;
    info.numChannels = static_cast<int>(reader->numChannels);
    info.numSamples = reader->lengthInSamples;
    info.durationSeconds = static_cast<double>(numSamples) / reader->sampleRate;

    outAudio.stereoBuffer.setSize(2, numSamples);
    outAudio.monoSamples.resize(static_cast<std::size_t>(numSamples), 0.0f);

    double sumSq = 0.0;
    double sumDc = 0.0;
    double peak = 0.0;

    const float* ch0 = rawBuf.getReadPointer(0);
    const float* ch1 = (info.numChannels > 1) ? rawBuf.getReadPointer(1) : ch0;
    float* outL = outAudio.stereoBuffer.getWritePointer(0);
    float* outR = outAudio.stereoBuffer.getWritePointer(1);

    for (int i = 0; i < numSamples; ++i)
    {
        const float l = ch0[i];
        const float r = ch1[i];
        const float m = 0.5f * (l + r);
        outL[i] = l;
        outR[i] = r;
        outAudio.monoSamples[static_cast<std::size_t>(i)] = m;

        peak = std::max(peak, static_cast<double>(std::max(std::abs(l), std::abs(r))));
        sumSq += static_cast<double>(m) * static_cast<double>(m);
        sumDc += static_cast<double>(m);
    }

    info.peakLinear = peak;
    info.peakDbfs = linearToDb(peak);
    info.rmsLinear = std::sqrt(sumSq / static_cast<double>(numSamples));
    info.rmsDbfs = linearToDb(info.rmsLinear);
    info.crestFactorDb = info.peakDbfs - info.rmsDbfs;
    info.dcOffset = sumDc / static_cast<double>(numSamples);

    outAudio.info = std::move(info);
    outAudio.analysisSampleRate = outAudio.info.sampleRate;
    return true;
}

AlignmentResult ReferenceAudioLab::alignSignals(LoadedAudio& refAudio,
                                                LoadedAudio& recAudio,
                                                bool applyLoudnessMatch)
{
    AlignmentResult res;
    res.refDurationSec = refAudio.info.durationSeconds;
    res.recDurationSec = recAudio.info.durationSeconds;
    res.durationDiffSec = recAudio.info.durationSeconds - refAudio.info.durationSeconds;

    // Resample ONLY analysis copy of recreation if sample rates differ (never touches pitch or original file)
    if (std::abs(refAudio.info.sampleRate - recAudio.info.sampleRate) >= 0.5)
    {
        recAudio.monoSamples = resampleMono(recAudio.monoSamples, recAudio.info.sampleRate, refAudio.info.sampleRate);
        recAudio.analysisSampleRate = refAudio.info.sampleRate;
    }
    const double sr = refAudio.info.sampleRate;

    res.refOnsetSample = detectSignalOnsetSample(refAudio.monoSamples, sr);
    res.recOnsetSample = detectSignalOnsetSample(recAudio.monoSamples, sr);
    res.refOnsetMs = (static_cast<double>(res.refOnsetSample) / sr) * 1000.0;
    res.recOnsetMs = (static_cast<double>(res.recOnsetSample) / sr) * 1000.0;

    // Extract onset-trimmed windows and refine alignment via normalized cross-correlation within +-10 ms
    const int corrSearchRadius = std::min<int>(static_cast<int>(sr * 0.015), 1024);
    const int corrWindow = std::min<int>(static_cast<int>(sr * 0.25),
                                         static_cast<int>(std::min(refAudio.monoSamples.size() - static_cast<std::size_t>(res.refOnsetSample),
                                                                   recAudio.monoSamples.size() - static_cast<std::size_t>(res.recOnsetSample))));

    int bestFineShift = 0;
    double bestCorr = -1.0;

    if (corrWindow > 64)
    {
        for (int shift = -corrSearchRadius; shift <= corrSearchRadius; ++shift)
        {
            const juce::int64 rStart = res.refOnsetSample;
            const juce::int64 cStart = res.recOnsetSample + shift;
            if (cStart < 0 || cStart + corrWindow >= static_cast<juce::int64>(recAudio.monoSamples.size()))
                continue;
            const double c = computePearsonCorrelation(
                refAudio.monoSamples.data() + rStart,
                recAudio.monoSamples.data() + cStart,
                static_cast<std::size_t>(corrWindow));
            if (c > bestCorr)
            {
                bestCorr = c;
                bestFineShift = shift;
            }
        }
    }

    const juce::int64 alignedRecStart = std::max<juce::int64>(0, res.recOnsetSample + bestFineShift);
    res.crossCorrOffsetSamples = alignedRecStart - res.refOnsetSample;
    res.latencyCompensationMs = (static_cast<double>(res.crossCorrOffsetSamples) / sr) * 1000.0;
    res.peakCrossCorrelation = std::max(0.0, bestCorr);

    const std::size_t refAvail = (refAudio.monoSamples.size() > static_cast<std::size_t>(res.refOnsetSample))
        ? (refAudio.monoSamples.size() - static_cast<std::size_t>(res.refOnsetSample))
        : 0;
    const std::size_t recAvail = (recAudio.monoSamples.size() > static_cast<std::size_t>(alignedRecStart))
        ? (recAudio.monoSamples.size() - static_cast<std::size_t>(alignedRecStart))
        : 0;
    const std::size_t overlapLen = std::min(refAvail, recAvail);

    res.alignedRef.assign(refAudio.monoSamples.begin() + res.refOnsetSample,
                          refAudio.monoSamples.begin() + res.refOnsetSample + static_cast<std::ptrdiff_t>(overlapLen));
    res.alignedRecRaw.assign(recAudio.monoSamples.begin() + alignedRecStart,
                             recAudio.monoSamples.begin() + alignedRecStart + static_cast<std::ptrdiff_t>(overlapLen));

    // Perceptual RMS gain matching over overlapping aligned region (pure linear scalar, zero spectral distortion)
    double sumRef = 0.0, sumRec = 0.0;
    for (std::size_t i = 0; i < overlapLen; ++i)
    {
        sumRef += static_cast<double>(res.alignedRef[i]) * static_cast<double>(res.alignedRef[i]);
        sumRec += static_cast<double>(res.alignedRecRaw[i]) * static_cast<double>(res.alignedRecRaw[i]);
    }
    const double rmsRef = std::sqrt(sumRef / static_cast<double>(std::max<std::size_t>(1, overlapLen)));
    const double rmsRec = std::sqrt(sumRec / static_cast<double>(std::max<std::size_t>(1, overlapLen)));

    if (applyLoudnessMatch && rmsRec > 1.0e-8 && rmsRef > 1.0e-8)
        res.perceptualGainLinear = std::clamp(rmsRef / rmsRec, 0.01, 100.0);
    else
        res.perceptualGainLinear = 1.0;

    res.perceptualGainDb = linearToDb(res.perceptualGainLinear, -60.0);

    res.alignedRecGainMatched.resize(overlapLen);
    const float g = static_cast<float>(res.perceptualGainLinear);
    for (std::size_t i = 0; i < overlapLen; ++i)
        res.alignedRecGainMatched[i] = res.alignedRecRaw[i] * g;

    return res;
}

SpectralAnalysisResult ReferenceAudioLab::analyzeSpectrum(const std::vector<float>& monoSignal,
                                                          double sampleRate,
                                                          int fftOrder)
{
    SpectralAnalysisResult out;
    out.fftSize = 1 << fftOrder;
    out.sampleRate = sampleRate;

    if (monoSignal.empty())
        return out;

    const auto complexBins = computeAvgComplexSpectrum(
        monoSignal, sampleRate, fftOrder,
        out.transientFluxPeak, out.transientCount,
        out.spectrogramDb, out.stftFrames, out.stftBins, out.stftHopMs);

    const int numBins = static_cast<int>(complexBins.size());
    out.frequenciesHz.resize(static_cast<std::size_t>(numBins));
    out.magnitudeDb.resize(static_cast<std::size_t>(numBins));

    const double binHz = sampleRate / static_cast<double>(out.fftSize);
    double numCentroid = 0.0, denCentroid = 0.0;
    double logGeomSum = 0.0;
    int flatCount = 0;
    std::vector<double> energies(static_cast<std::size_t>(numBins), 0.0);
    double totalEnergy = 0.0;

    for (int k = 0; k < numBins; ++k)
    {
        const double hz = static_cast<double>(k) * binHz;
        const double mag = complexBins[static_cast<std::size_t>(k)].first;
        out.frequenciesHz[static_cast<std::size_t>(k)] = static_cast<float>(hz);
        out.magnitudeDb[static_cast<std::size_t>(k)] = static_cast<float>(linearToDb(mag, -120.0));

        if (k >= 1 && hz <= 20000.0)
        {
            const double p = mag * mag;
            energies[static_cast<std::size_t>(k)] = p;
            totalEnergy += p;
            numCentroid += hz * mag;
            denCentroid += mag;
            if (hz >= 40.0)
            {
                logGeomSum += std::log(std::max(p, 1.0e-18));
                ++flatCount;
            }
        }
    }

    out.spectralCentroidHz = (denCentroid > 1.0e-12) ? (numCentroid / denCentroid) : 0.0;

    double cumEnergy = 0.0;
    const double rollTarget = totalEnergy * 0.85;
    for (int k = 1; k < numBins; ++k)
    {
        cumEnergy += energies[static_cast<std::size_t>(k)];
        if (cumEnergy >= rollTarget)
        {
            out.spectralRolloff85Hz = out.frequenciesHz[static_cast<std::size_t>(k)];
            break;
        }
    }

    if (flatCount > 0 && totalEnergy > 1.0e-18)
    {
        const double geomMean = std::exp(logGeomSum / static_cast<double>(flatCount));
        const double arithMean = totalEnergy / static_cast<double>(flatCount);
        out.spectralFlatness = std::clamp(geomMean / arithMean, 0.0, 1.0);
    }

    // Fundamental frequency estimation via YIN on strongest active window
    const int yinWin = std::min<int>(static_cast<int>(monoSignal.size()), 4096);
    const int startPos = std::min<int>(static_cast<int>(monoSignal.size()) / 6,
                                       std::max<int>(0, static_cast<int>(monoSignal.size()) - yinWin));
    out.fundamentalHz = estimateFundamentalYin(monoSignal.data() + startPos, yinWin, sampleRate, out.f0Confidence);
    out.detectedNote = formatMidiNoteAndCents(out.fundamentalHz, out.centsDeviation);

    // Harmonic distribution H1..H16
    if (out.fundamentalHz > 20.0)
    {
        double h1Db = -120.0;
        for (int h = 1; h <= 16; ++h)
        {
            const double targetHz = out.fundamentalHz * static_cast<double>(h);
            if (targetHz >= sampleRate * 0.48)
                break;

            const int centerBin = static_cast<int>(std::lround(targetHz / binHz));
            double peakDb = -120.0;
            double peakHz = targetHz;
            for (int b = std::max(1, centerBin - 3); b <= std::min(numBins - 1, centerBin + 3); ++b)
            {
                if (out.magnitudeDb[static_cast<std::size_t>(b)] > peakDb)
                {
                    peakDb = out.magnitudeDb[static_cast<std::size_t>(b)];
                    peakHz = out.frequenciesHz[static_cast<std::size_t>(b)];
                }
            }
            if (h == 1)
                h1Db = peakDb;
            HarmonicPartial hp;
            hp.harmonicNumber = h;
            hp.frequencyHz = peakHz;
            hp.magnitudeDb = peakDb - h1Db; // dBc relative to H1
            out.harmonics.push_back(hp);
        }
    }

    return out;
}

TemporalAnalysisResult ReferenceAudioLab::analyzeTemporal(const std::vector<float>& monoSignal,
                                                          double sampleRate)
{
    TemporalAnalysisResult out;
    out.windowHopMs = 5.0;
    if (monoSignal.empty() || sampleRate <= 0.0)
        return out;

    const int hopSamples = std::max(1, static_cast<int>(std::lround(sampleRate * 0.005))); // 5 ms
    const int winSamples = hopSamples * 2;                                                // 10 ms smoothed window

    double globalPeak = 0.0;
    double globalSq = 0.0;
    for (float s : monoSignal)
    {
        globalPeak = std::max(globalPeak, static_cast<double>(std::abs(s)));
        globalSq += static_cast<double>(s) * static_cast<double>(s);
    }
    out.peakLinear = globalPeak;
    out.peakDbfs = linearToDb(globalPeak);
    out.rmsLinear = std::sqrt(globalSq / static_cast<double>(monoSignal.size()));
    out.rmsDbfs = linearToDb(out.rmsLinear);

    for (std::size_t pos = 0; pos < monoSignal.size(); pos += static_cast<std::size_t>(hopSamples))
    {
        const std::size_t end = std::min(monoSignal.size(), pos + static_cast<std::size_t>(winSamples));
        double sq = 0.0;
        float wPeak = 0.0f;
        for (std::size_t i = pos; i < end; ++i)
        {
            const float a = std::abs(monoSignal[i]);
            wPeak = std::max(wPeak, a);
            sq += static_cast<double>(a) * static_cast<double>(a);
        }
        const float rms = static_cast<float>(std::sqrt(sq / static_cast<double>(end - pos)));
        out.timeSeconds.push_back(static_cast<float>(static_cast<double>(pos) / sampleRate));
        out.envelopeLinear.push_back(rms);
        out.rmsWindowDb.push_back(static_cast<float>(linearToDb(rms)));
    }

    if (out.envelopeLinear.size() < 4)
        return out;

    // Peak envelope index
    auto maxIt = std::max_element(out.envelopeLinear.begin(), out.envelopeLinear.end());
    const std::size_t peakIdx = static_cast<std::size_t>(std::distance(out.envelopeLinear.begin(), maxIt));
    const float envPeak = *maxIt;
    if (envPeak <= 1.0e-7f)
        return out;

    // Attack: 10% -> 90% of envelope peak
    std::size_t idx10 = 0, idx90 = peakIdx;
    for (std::size_t i = 0; i <= peakIdx; ++i)
    {
        if (out.envelopeLinear[i] >= envPeak * 0.10f)
        {
            idx10 = i;
            break;
        }
    }
    for (std::size_t i = idx10; i <= peakIdx; ++i)
    {
        if (out.envelopeLinear[i] >= envPeak * 0.90f)
        {
            idx90 = i;
            break;
        }
    }
    out.attackMs = static_cast<double>(idx90 - idx10) * out.windowHopMs;

    // Active tail end (-45 dB below envelope peak)
    std::size_t activeEnd = out.envelopeLinear.size() - 1;
    for (std::size_t i = out.envelopeLinear.size(); i-- > peakIdx;)
    {
        if (out.envelopeLinear[i] >= envPeak * 0.006f)
        {
            activeEnd = i;
            break;
        }
    }

    // Sustain plate estimate: median over middle 45%..70% of active duration after peak
    const std::size_t spanAfterPeak = (activeEnd > peakIdx) ? (activeEnd - peakIdx) : 0;
    if (spanAfterPeak >= 6)
    {
        const std::size_t midA = peakIdx + (spanAfterPeak * 40) / 100;
        const std::size_t midB = std::min(activeEnd, peakIdx + (spanAfterPeak * 70) / 100);
        std::vector<float> midVals(out.envelopeLinear.begin() + static_cast<std::ptrdiff_t>(midA),
                                   out.envelopeLinear.begin() + static_cast<std::ptrdiff_t>(midB + 1));
        std::sort(midVals.begin(), midVals.end());
        const float sustainLin = midVals[midVals.size() / 2];
        out.sustainLevelDb = linearToDb(sustainLin);

        // Decay: time from peak to within 10% above sustain plateau
        const float decayTarget = sustainLin + (envPeak - sustainLin) * 0.10f;
        std::size_t decayIdx = peakIdx;
        for (std::size_t i = peakIdx; i <= midA; ++i)
        {
            decayIdx = i;
            if (out.envelopeLinear[i] <= decayTarget)
                break;
        }
        out.decayMs = static_cast<double>(decayIdx - peakIdx) * out.windowHopMs;

        // Release: drop from 90% sustain down to -40 dB (end tail)
        std::size_t relStart = midB;
        for (std::size_t i = activeEnd; i-- > midB;)
        {
            if (out.envelopeLinear[i] >= sustainLin * 0.85f)
            {
                relStart = i;
                break;
            }
        }
        out.releaseMs = static_cast<double>(activeEnd - relStart) * out.windowHopMs;
    }
    else
    {
        out.sustainLevelDb = out.rmsDbfs;
        out.decayMs = static_cast<double>(spanAfterPeak) * out.windowHopMs;
        out.releaseMs = 0.0;
    }

    return out;
}

DifferenceMetrics ReferenceAudioLab::computeDifferences(const LoadedAudio& refAudio,
                                                          const LoadedAudio& recAudio,
                                                          const AlignmentResult& align,
                                                          const SpectralAnalysisResult& refSpec,
                                                          const SpectralAnalysisResult& recSpec,
                                                          const TemporalAnalysisResult& refTemp,
                                                          const TemporalAnalysisResult& recTemp)
{
    DifferenceMetrics d;

    // 1. Raw level / volume differences
    d.rawRmsDiffDb = recAudio.info.rmsDbfs - refAudio.info.rmsDbfs;
    d.rawPeakDiffDb = recAudio.info.peakDbfs - refAudio.info.peakDbfs;

    const std::size_t n = std::min(align.alignedRef.size(), align.alignedRecRaw.size());
    if (n > 0)
    {
        double sqRaw = 0.0;
        double sqMatched = 0.0;
        double sqRef = 0.0;
        for (std::size_t i = 0; i < n; ++i)
        {
            const double r = static_cast<double>(align.alignedRef[i]);
            const double cRaw = static_cast<double>(align.alignedRecRaw[i]);
            const double cMat = static_cast<double>(align.alignedRecGainMatched[i]);
            const double er = r - cRaw;
            const double em = r - cMat;
            sqRaw += er * er;
            sqMatched += em * em;
            sqRef += r * r;
        }
        d.rmsErrorRaw = std::sqrt(sqRaw / static_cast<double>(n));
        d.rmsErrorGainMatched = std::sqrt(sqMatched / static_cast<double>(n));
        d.cancellationResidueRmsDbfs = linearToDb(d.rmsErrorGainMatched);
        const double refRms = std::sqrt(sqRef / static_cast<double>(n));
        d.cancellationDepthDb = linearToDb(refRms) - d.cancellationResidueRmsDbfs;
        d.waveformCorrelation = computePearsonCorrelation(align.alignedRef.data(), align.alignedRecGainMatched.data(), n);
        d.cancellationMeaningful = (std::abs(d.waveformCorrelation) >= 0.45);
    }

    // 2. Spectral / timbral differences (computed cleanly on gain-matched FFTs)
    const int numBins = static_cast<int>(std::min(refSpec.magnitudeDb.size(), recSpec.magnitudeDb.size()));
    double lsdSq = 0.0;
    double rmseSq = 0.0;
    int activeBins = 0;
    for (int k = 1; k < numBins; ++k)
    {
        const float hz = refSpec.frequenciesHz[static_cast<std::size_t>(k)];
        if (hz < 25.0f || hz > 18000.0f)
            continue;
        const double a = static_cast<double>(refSpec.magnitudeDb[static_cast<std::size_t>(k)]);
        const double b = static_cast<double>(recSpec.magnitudeDb[static_cast<std::size_t>(k)]);
        if (a <= -95.0 && b <= -95.0)
            continue;
        const double diff = std::clamp(a, -95.0, 0.0) - std::clamp(b, -95.0, 0.0);
        lsdSq += diff * diff;
        rmseSq += diff * diff;
        ++activeBins;
    }
    if (activeBins > 0)
    {
        d.logSpectralDistanceDb = std::sqrt(lsdSq / static_cast<double>(activeBins));
        d.spectralMagnitudeRmseDb = d.logSpectralDistanceDb;
    }

    d.spectralCentroidDiffHz = recSpec.spectralCentroidHz - refSpec.spectralCentroidHz;
    d.spectralRolloffDiffHz = recSpec.spectralRolloff85Hz - refSpec.spectralRolloff85Hz;

    if (refSpec.fundamentalHz > 20.0 && recSpec.fundamentalHz > 20.0)
        d.fundamentalDiffCents = 1200.0 * std::log2(recSpec.fundamentalHz / refSpec.fundamentalHz);

    // Harmonic profile cosine similarity on H1..H12 linear relative amplitudes
    const std::size_t numHarm = std::min(refSpec.harmonics.size(), recSpec.harmonics.size());
    if (numHarm >= 2)
    {
        double dot = 0.0, na = 0.0, nb = 0.0;
        for (std::size_t i = 0; i < numHarm; ++i)
        {
            const double ha = dbToLinear(refSpec.harmonics[i].magnitudeDb);
            const double hb = dbToLinear(recSpec.harmonics[i].magnitudeDb);
            dot += ha * hb;
            na += ha * ha;
            nb += hb * hb;
        }
        const double denom = std::sqrt(na * nb);
        d.harmonicCosineSimilarity = (denom > 1.0e-12) ? std::clamp(dot / denom, 0.0, 1.0) : 0.0;
    }

    // Spectrogram delta
    const int minFrames = std::min(refSpec.stftFrames, recSpec.stftFrames);
    const int bins = std::min(refSpec.stftBins, recSpec.stftBins);
    if (minFrames > 0 && bins > 0)
    {
        double sumAbs = 0.0;
        int cnt = 0;
        for (int f = 0; f < minFrames; ++f)
        {
            for (int b = 1; b < bins; ++b)
            {
                const float ra = refSpec.spectrogramDb[static_cast<std::size_t>(f * refSpec.stftBins + b)];
                const float rb = recSpec.spectrogramDb[static_cast<std::size_t>(f * recSpec.stftBins + b)];
                sumAbs += std::abs(static_cast<double>(ra - rb));
                ++cnt;
            }
        }
        d.spectrogramDeltaDb = sumAbs / static_cast<double>(std::max(1, cnt));
    }

    // 3. Temporal & phase differences
    d.latencyOffsetMs = align.latencyCompensationMs;
    d.durationDiffSec = align.durationDiffSec;
    d.attackDiffMs = recTemp.attackMs - refTemp.attackMs;
    d.decayDiffMs = recTemp.decayMs - refTemp.decayMs;
    d.sustainDiffDb = recTemp.sustainLevelDb - refTemp.sustainLevelDb;
    d.releaseDiffMs = recTemp.releaseMs - refTemp.releaseMs;

    const std::size_t envN = std::min(refTemp.envelopeLinear.size(), recTemp.envelopeLinear.size());
    if (envN > 3)
        d.envelopeCorrelation = computePearsonCorrelation(refTemp.envelopeLinear.data(), recTemp.envelopeLinear.data(), envN);

    d.meanCoherentPhaseDiffDeg = computeMeanCoherentPhaseDiffDeg(
        align.alignedRef, align.alignedRecGainMatched, refAudio.info.sampleRate);

    return d;
}

void ReferenceAudioLab::buildInsights(ComparisonSummary& s)
{
    s.observations.clear();
    s.recommendations.clear();

    const auto& d = s.differences;
    const auto& refS = s.refSpectrum;
    const auto& recS = s.recSpectrum;

    if (std::abs(d.rawRmsDiffDb) >= 1.5)
    {
        s.observations.add(juce::String::formatted(
            "Level offset detected: Recreation RMS is %+.2f dB vs Reference (gain match applied: %+.2f dB before timbral analysis).",
            d.rawRmsDiffDb, s.alignment.perceptualGainDb));
        s.recommendations.add("Adjust OSC Volume / Master Volume compensation to match reference RMS before A/B listening.");
    }
    else
    {
        s.observations.add(juce::String::formatted("Nominal RMS levels match closely (diff %+.2f dB).", d.rawRmsDiffDb));
    }

    if (std::abs(d.fundamentalDiffCents) >= 8.0 && refS.fundamentalHz > 20.0 && recS.fundamentalHz > 20.0)
    {
        s.observations.add(juce::String::formatted(
            "Pitch / tuning discrepancy: Ref f0 = %.2f Hz (%s) vs Rec f0 = %.2f Hz (%s), delta = %+.1f cents.",
            refS.fundamentalHz, refS.detectedNote.toRawUTF8(),
            recS.fundamentalHz, recS.detectedNote.toRawUTF8(),
            d.fundamentalDiffCents));
        s.recommendations.add("Check Octave / Semi / Cent tuning or MIDI root note calibration.");
    }

    if (d.logSpectralDistanceDb > 4.5 || std::abs(d.spectralCentroidDiffHz) > 250.0)
    {
        const juce::String dir = (d.spectralCentroidDiffHz > 0.0) ? "brighter" : "darker";
        s.observations.add(juce::String::formatted(
            "Timbral difference detected after loudness equalization: LSD = %.2f dB, Centroid diff = %+.0f Hz (Recreation is %s), Harmonic cosine similarity = %.3f.",
            d.logSpectralDistanceDb, d.spectralCentroidDiffHz, dir.toRawUTF8(), d.harmonicCosineSimilarity));
        if (d.spectralCentroidDiffHz < -250.0)
            s.recommendations.add("Recreation lacks upper-frequency energy: raise Filter Cutoff / Filter Env Amount, increase Graintable Shift, or check anti-aliasing rolloff.");
        else if (d.spectralCentroidDiffHz > 250.0)
            s.recommendations.add("Recreation has excess high-frequency content: tighten Filter LP12/BP12 cutoff, reduce Shaper drive/quant, or soften Graintable Shift.");
    }
    else
    {
        s.observations.add(juce::String::formatted(
            "Strong timbral alignment after loudness match: LSD = %.2f dB, Harmonic cosine similarity = %.3f.",
            d.logSpectralDistanceDb, d.harmonicCosineSimilarity));
    }

    if (std::abs(d.attackDiffMs) > 15.0 || std::abs(d.decayDiffMs) > 60.0 || std::abs(d.sustainDiffDb) > 3.0)
    {
        s.observations.add(juce::String::formatted(
            "Envelope mismatch: dAttack=%+.1f ms, dDecay=%+.1f ms, dSustain=%+.2f dB, dRelease=%+.1f ms (Envelope corr=%.3f).",
            d.attackDiffMs, d.decayDiffMs, d.sustainDiffDb, d.releaseDiffMs, d.envelopeCorrelation));
        s.recommendations.add("Calibrate OSC A/B ADSR curves and Filter Env Attack/Decay times against the plotted envelope overlay.");
    }

    if (d.cancellationMeaningful)
    {
        s.observations.add(juce::String::formatted(
            "Phase-coherent alignment achieved (r = %.3f, cancellation depth = %.2f dB, residue = %.2f dBFS).",
            d.waveformCorrelation, d.cancellationDepthDb, d.cancellationResidueRmsDbfs));
    }
    else
    {
        s.observations.add(juce::String::formatted(
            "Waveform cancellation is not diagnostic (r = %.3f, phase diff = %.1f deg) — expected when oscillators start with independent/free-running phase or LFO motion; rely on FFT, Harmonic Profile, and Envelope metrics.",
            d.waveformCorrelation, d.meanCoherentPhaseDiffDeg));
    }

    if (s.observations.size() < 2)
        s.observations.add("Metrics recorded cleanly without signal anomalies.");
}

bool ReferenceAudioLab::renderChartsAndWriteReport(const juce::File& reportsRootDir,
                                                   ComparisonSummary& summary,
                                                   juce::String& outError)
{
    if (!reportsRootDir.createDirectory())
    {
        outError = "Cannot create reports root directory: " + reportsRootDir.getFullPathName();
        return false;
    }

    const auto safeLabel = juce::File::createLegalFileName(
        summary.testName.isNotEmpty() ? summary.testName : "comparison").replace(" ", "_");
    const auto stamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");
    const auto runDir = reportsRootDir.getChildFile(stamp + "_" + safeLabel);
    if (!runDir.createDirectory())
    {
        outError = "Cannot create report directory: " + runDir.getFullPathName();
        return false;
    }

    constexpr int W = 1200;
    constexpr int H = 460;
    constexpr int padL = 70;
    constexpr int padR = 24;
    constexpr int padT = 44;
    constexpr int padB = 42;
    const juce::Rectangle<int> plotBox(padL, padT, W - padL - padR, H - padT - padB);

    const juce::Colour bgCol(0xff141915);
    const juce::Colour panelCol(0xff1b231c);
    const juce::Colour gridCol(0xff2b382d);
    const juce::Colour refCol(0xff4cd964);  // Bright reference green
    const juce::Colour recCol(0xffffa726);  // Contrast amber-orange
    const juce::Colour resCol(0xffe05263);  // Residue crimson

    auto drawAxesFrame = [&](juce::Graphics& g, const juce::String& title, const juce::String& xLbl, const juce::String& yLbl)
    {
        g.fillAll(bgCol);
        g.setColour(panelCol);
        g.fillRect(plotBox);
        g.setColour(gridCol);
        for (int i = 0; i <= 5; ++i)
        {
            const int yy = plotBox.getY() + (plotBox.getHeight() * i) / 5;
            g.drawHorizontalLine(yy, static_cast<float>(plotBox.getX()), static_cast<float>(plotBox.getRight()));
        }
        for (int i = 0; i <= 8; ++i)
        {
            const int xx = plotBox.getX() + (plotBox.getWidth() * i) / 8;
            g.drawVerticalLine(xx, static_cast<float>(plotBox.getY()), static_cast<float>(plotBox.getBottom()));
        }
        g.setColour(juce::Colours::white.withAlpha(0.28f));
        g.drawRect(plotBox, 1);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
        g.drawText(title, padL, 10, W - padL - padR, 26, juce::Justification::centredLeft);

        g.setColour(juce::Colours::lightgrey);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText(xLbl, padL, H - 28, plotBox.getWidth(), 20, juce::Justification::centred);
        g.drawText(yLbl, 6, padT, padL - 10, 20, juce::Justification::centredLeft);
    };

    // Chart 1: Aligned Waveform Overlay + Cancellation Residue
    {
        juce::Image img(juce::Image::RGB, W, H, true);
        juce::Graphics g(img);
        drawAxesFrame(g, "Aligned Waveform Overlay (Gain-Matched) & Cancellation Residue", "Time (aligned samples)", "Amp");

        const auto& r = summary.alignment.alignedRef;
        const auto& c = summary.alignment.alignedRecGainMatched;
        const std::size_t n = std::min(r.size(), c.size());
        if (n > 2)
        {
            const int topH = plotBox.getHeight() * 62 / 100;
            const int botH = plotBox.getHeight() - topH - 12;
            const float cyTop = static_cast<float>(plotBox.getY() + topH / 2);
            const float cyBot = static_cast<float>(plotBox.getBottom() - botH / 2);

            float maxV = 0.01f;
            for (std::size_t i = 0; i < n; ++i)
                maxV = std::max({ maxV, std::abs(r[i]), std::abs(c[i]) });

            auto plotTrace = [&](bool isRef, bool isResidue)
            {
                juce::Path p;
                for (int px = 0; px < plotBox.getWidth(); ++px)
                {
                    const std::size_t idx0 = (static_cast<std::size_t>(px) * n) / static_cast<std::size_t>(plotBox.getWidth());
                    const std::size_t idx1 = std::min(n, ((static_cast<std::size_t>(px + 1) * n) / static_cast<std::size_t>(plotBox.getWidth())) + 1);
                    float lo = 1.0f, hi = -1.0f;
                    for (std::size_t i = idx0; i < idx1; ++i)
                    {
                        const float v = isResidue ? (r[i] - c[i]) : (isRef ? r[i] : c[i]);
                        lo = std::min(lo, v);
                        hi = std::max(hi, v);
                    }
                    const float x = static_cast<float>(plotBox.getX() + px);
                    const float scale = (isResidue ? (botH * 0.45f) : (topH * 0.45f)) / maxV;
                    const float base = isResidue ? cyBot : cyTop;
                    const float y1 = base - hi * scale;
                    const float y2 = base - lo * scale;
                    if (px == 0) p.startNewSubPath(x, y1);
                    else p.lineTo(x, y1);
                    p.lineTo(x, y2);
                }
                g.strokePath(p, juce::PathStrokeType(1.1f));
            };

            g.setColour(refCol.withAlpha(0.85f));
            plotTrace(true, false);
            g.setColour(recCol.withAlpha(0.70f));
            plotTrace(false, false);
            g.setColour(resCol.withAlpha(0.90f));
            plotTrace(false, true);

            g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
            g.setColour(refCol); g.drawText("Reference", W - 310, 14, 90, 20, juce::Justification::right);
            g.setColour(recCol); g.drawText("Recreation", W - 210, 14, 90, 20, juce::Justification::right);
            g.setColour(resCol); g.drawText("Residue", W - 110, 14, 80, 20, juce::Justification::right);
        }
        const auto f = runDir.getChildFile("01_waveform_overlay_residue.png");
        if (saveImagePng(img, f)) summary.generatedFiles.add(f.getFileName());
    }

    // Chart 2: Spectral FFT Magnitude Overlay (20 Hz - 20 kHz log axis)
    {
        juce::Image img(juce::Image::RGB, W, H, true);
        juce::Graphics g(img);
        drawAxesFrame(g, "FFT Spectral Magnitude Overlay (20 Hz - 20 kHz, -100 to 0 dBFS)", "Frequency (Hz, Log)", "dBFS");

        const double fMin = 20.0, fMax = 20000.0;
        const double lMin = std::log10(fMin), lMax = std::log10(fMax);

        auto drawSpec = [&](const SpectralAnalysisResult& spec, juce::Colour col)
        {
            if (spec.frequenciesHz.size() < 4) return;
            juce::Path p;
            bool started = false;
            for (int px = 0; px < plotBox.getWidth(); ++px)
            {
                const double t0 = static_cast<double>(px) / plotBox.getWidth();
                const double t1 = static_cast<double>(px + 1) / plotBox.getWidth();
                const double hz0 = std::pow(10.0, lMin + t0 * (lMax - lMin));
                const double hz1 = std::pow(10.0, lMin + t1 * (lMax - lMin));
                float maxDb = -100.0f;
                for (std::size_t k = 1; k < spec.frequenciesHz.size(); ++k)
                {
                    const double hz = spec.frequenciesHz[k];
                    if (hz >= hz0 && hz <= std::max(hz1, hz0 * 1.02))
                        maxDb = std::max(maxDb, spec.magnitudeDb[k]);
                    if (hz > hz1 * 1.1) break;
                }
                const float normY = std::clamp((maxDb + 100.0f) / 100.0f, 0.0f, 1.0f);
                const float x = static_cast<float>(plotBox.getX() + px);
                const float y = static_cast<float>(plotBox.getBottom()) - normY * static_cast<float>(plotBox.getHeight());
                if (!started) { p.startNewSubPath(x, y); started = true; }
                else p.lineTo(x, y);
            }
            g.setColour(col);
            g.strokePath(p, juce::PathStrokeType(1.6f));
        };

        drawSpec(summary.refSpectrum, refCol);
        drawSpec(summary.recSpectrum, recCol.withAlpha(0.88f));

        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.setColour(refCol); g.drawText("Reference FFT", W - 240, 14, 100, 20, juce::Justification::right);
        g.setColour(recCol); g.drawText("Recreation FFT", W - 125, 14, 100, 20, juce::Justification::right);

        const auto f = runDir.getChildFile("02_spectral_fft_overlay.png");
        if (saveImagePng(img, f)) summary.generatedFiles.add(f.getFileName());
    }

    // Chart 3: Side-by-Side Spectrogram (Top: Reference, Bottom: Recreation)
    {
        juce::Image img(juce::Image::RGB, W, H, true);
        juce::Graphics g(img);
        drawAxesFrame(g, "STFT Spectrogram Comparison (Top: Reference | Bottom: Recreation)", "Time Frames", "Freq");

        const int halfH = (plotBox.getHeight() - 10) / 2;
        auto drawSpecMap = [&](const SpectralAnalysisResult& spec, int topY, int boxH)
        {
            if (spec.stftFrames < 1 || spec.stftBins < 2) return;
            for (int px = 0; px < plotBox.getWidth(); ++px)
            {
                const int fr = std::min(spec.stftFrames - 1, (px * spec.stftFrames) / plotBox.getWidth());
                for (int py = 0; py < boxH; ++py)
                {
                    const int bin = std::min(spec.stftBins - 1, ((boxH - 1 - py) * (spec.stftBins / 2)) / std::max(1, boxH));
                    const float db = spec.spectrogramDb[static_cast<std::size_t>(fr * spec.stftBins + bin)];
                    const float norm = (db + 90.0f) / 85.0f;
                    img.setPixelAt(plotBox.getX() + px, topY + py, spectrogramColor(norm));
                }
            }
        };
        drawSpecMap(summary.refSpectrum, plotBox.getY(), halfH);
        drawSpecMap(summary.recSpectrum, plotBox.getY() + halfH + 10, halfH);

        const auto f = runDir.getChildFile("03_spectrogram_comparison.png");
        if (saveImagePng(img, f)) summary.generatedFiles.add(f.getFileName());
    }

    // Chart 4: Temporal Amplitude Envelope & Windowed RMS (dB)
    {
        juce::Image img(juce::Image::RGB, W, H, true);
        juce::Graphics g(img);
        drawAxesFrame(g, "Temporal Envelope & Windowed RMS Overlay (5 ms frames, -80 to 0 dBFS)", "Time (frames)", "RMS dBFS");

        auto drawEnv = [&](const TemporalAnalysisResult& t, juce::Colour col)
        {
            if (t.rmsWindowDb.size() < 2) return;
            juce::Path p;
            const std::size_t n = t.rmsWindowDb.size();
            for (std::size_t i = 0; i < n; ++i)
            {
                const float x = static_cast<float>(plotBox.getX()) + (static_cast<float>(i) / static_cast<float>(n - 1)) * static_cast<float>(plotBox.getWidth());
                const float norm = std::clamp((t.rmsWindowDb[i] + 80.0f) / 80.0f, 0.0f, 1.0f);
                const float y = static_cast<float>(plotBox.getBottom()) - norm * static_cast<float>(plotBox.getHeight());
                if (i == 0) p.startNewSubPath(x, y);
                else p.lineTo(x, y);
            }
            g.setColour(col);
            g.strokePath(p, juce::PathStrokeType(1.8f));
        };
        drawEnv(summary.refTemporal, refCol);
        drawEnv(summary.recTemporal, recCol);

        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.setColour(refCol); g.drawText("Reference RMS Env", W - 270, 14, 120, 20, juce::Justification::right);
        g.setColour(recCol); g.drawText("Recreation RMS Env", W - 135, 14, 125, 20, juce::Justification::right);

        const auto f = runDir.getChildFile("04_envelope_adsr_rms.png");
        if (saveImagePng(img, f)) summary.generatedFiles.add(f.getFileName());
    }

    // Write REPORT.md
    std::ostringstream md;
    md << "# Reference Audio Laboratory — Comparison Report\n\n";
    md << "- **Test Label:** " << summary.testName << "\n";
    md << "- **Timestamp (UTC/Local):** " << summary.timestampIso << "\n";
    md << "- **Parameters / Notes:** " << (summary.parametersNotes.isNotEmpty() ? summary.parametersNotes : "N/A") << "\n\n";

    md << "## 1. Imported WAV Files (Original Files Unmodified)\n\n";
    md << "| Role | File | Sample Rate | Bit Depth | Channels | Duration | Peak (dBFS) | RMS (dBFS) | Crest Factor |\n";
    md << "|---|---|---|---|---|---|---|---|---|\n";
    const auto writeInfoRow = [&](const char* role, const WavFileInfo& wi)
    {
        md << "| " << role << " | `" << wi.file.getFileName() << "` | "
           << std::fixed << std::setprecision(0) << wi.sampleRate << " Hz | "
           << wi.bitDepth << "-bit " << (wi.isFloatingPoint ? "float" : "PCM") << " | "
           << wi.numChannels << " | " << std::setprecision(3) << wi.durationSeconds << " s | "
           << std::setprecision(2) << wi.peakDbfs << " | " << wi.rmsDbfs << " | "
           << wi.crestFactorDb << " dB |\n";
    };
    writeInfoRow("Reference", summary.reference.info);
    writeInfoRow("Recreation", summary.recreation.info);

    md << "\n## 2. Alignment & Gain Compensation\n\n";
    md << "- **Reference Onset:** `" << summary.alignment.refOnsetSample << "` samples (" << std::setprecision(2) << summary.alignment.refOnsetMs << " ms)\n";
    md << "- **Recreation Onset:** `" << summary.alignment.recOnsetSample << "` samples (" << summary.alignment.recOnsetMs << " ms)\n";
    md << "- **Latency / Offset Compensation:** `" << summary.alignment.crossCorrOffsetSamples << "` samples (" << std::showpos << summary.alignment.latencyCompensationMs << std::noshowpos << " ms), onset cross-corr = `" << std::setprecision(3) << summary.alignment.peakCrossCorrelation << "`\n";
    md << "- **Duration Difference:** `" << std::showpos << std::setprecision(3) << summary.alignment.durationDiffSec << std::noshowpos << " s`\n";
    md << "- **Perceptual Gain Match Applied to Copy:** `" << std::showpos << std::setprecision(2) << summary.alignment.perceptualGainDb << std::noshowpos << " dB` (linear `" << std::setprecision(4) << summary.alignment.perceptualGainLinear << "x`)\n\n";

    md << "## 3. Spectral Analysis (FFT 8192-pt + STFT + Transients)\n\n";
    md << "| Metric | Reference | Recreation | Delta |\n|---|---|---|---|\n";
    md << "| Fundamental `f0` | " << std::setprecision(2) << summary.refSpectrum.fundamentalHz << " Hz (" << summary.refSpectrum.detectedNote << ") | "
       << summary.recSpectrum.fundamentalHz << " Hz (" << summary.recSpectrum.detectedNote << ") | "
       << std::showpos << std::setprecision(1) << summary.differences.fundamentalDiffCents << std::noshowpos << " cents |\n";
    md << "| Spectral Centroid | " << std::setprecision(1) << summary.refSpectrum.spectralCentroidHz << " Hz | "
       << summary.recSpectrum.spectralCentroidHz << " Hz | "
       << std::showpos << summary.differences.spectralCentroidDiffHz << std::noshowpos << " Hz |\n";
    md << "| Spectral Rolloff (85%) | " << summary.refSpectrum.spectralRolloff85Hz << " Hz | "
       << summary.recSpectrum.spectralRolloff85Hz << " Hz | "
       << std::showpos << summary.differences.spectralRolloffDiffHz << std::noshowpos << " Hz |\n";
    md << "| Spectral Flatness | " << std::setprecision(4) << summary.refSpectrum.spectralFlatness << " | "
       << summary.recSpectrum.spectralFlatness << " | -- |\n";
    md << "| Transient Count / Flux Peak | " << summary.refSpectrum.transientCount << " / " << std::setprecision(2) << summary.refSpectrum.transientFluxPeak << " | "
       << summary.recSpectrum.transientCount << " / " << summary.recSpectrum.transientFluxPeak << " | -- |\n";

    if (!summary.refSpectrum.harmonics.empty() && !summary.recSpectrum.harmonics.empty())
    {
        md << "\n### Harmonic Distribution (`H1..H8`, dBc relative to `H1`)\n\n";
        md << "| Harmonic | Ref (Hz / dBc) | Rec (Hz / dBc) | Delta (dB) |\n|---|---|---|---|\n";
        const std::size_t hMax = std::min<std::size_t>(8, std::min(summary.refSpectrum.harmonics.size(), summary.recSpectrum.harmonics.size()));
        for (std::size_t i = 0; i < hMax; ++i)
        {
            const auto& hr = summary.refSpectrum.harmonics[i];
            const auto& hc = summary.recSpectrum.harmonics[i];
            md << "| H" << hr.harmonicNumber << " | " << std::setprecision(1) << hr.frequencyHz << " Hz / " << std::setprecision(2) << hr.magnitudeDb
               << " dBc | " << std::setprecision(1) << hc.frequencyHz << " Hz / " << std::setprecision(2) << hc.magnitudeDb
               << " dBc | " << std::showpos << (hc.magnitudeDb - hr.magnitudeDb) << std::noshowpos << " dB |\n";
        }
    }

    md << "\n## 4. Temporal Analysis & Envelope (ADSR)\n\n";
    md << "| Metric | Reference | Recreation | Delta |\n|---|---|---|---|\n";
    md << "| Attack (10%-90%) | " << std::setprecision(1) << summary.refTemporal.attackMs << " ms | " << summary.recTemporal.attackMs << " ms | " << std::showpos << summary.differences.attackDiffMs << std::noshowpos << " ms |\n";
    md << "| Decay | " << summary.refTemporal.decayMs << " ms | " << summary.recTemporal.decayMs << " ms | " << std::showpos << summary.differences.decayDiffMs << std::noshowpos << " ms |\n";
    md << "| Sustain Plateau | " << std::setprecision(2) << summary.refTemporal.sustainLevelDb << " dBFS | " << summary.recTemporal.sustainLevelDb << " dBFS | " << std::showpos << summary.differences.sustainDiffDb << std::noshowpos << " dB |\n";
    md << "| Release | " << std::setprecision(1) << summary.refTemporal.releaseMs << " ms | " << summary.recTemporal.releaseMs << " ms | " << std::showpos << summary.differences.releaseDiffMs << std::noshowpos << " ms |\n";

    md << "\n## 5. Multi-Metric Difference Summary (Volume vs Timbre)\n\n";
    md << "- **Volume / Level Differences (Pre-Gain Match):**\n";
    md << "  - Raw RMS Difference: `" << std::showpos << std::setprecision(2) << summary.differences.rawRmsDiffDb << std::noshowpos << " dB`\n";
    md << "  - Raw Peak Difference: `" << std::showpos << summary.differences.rawPeakDiffDb << std::noshowpos << " dB`\n";
    md << "  - Raw Waveform RMS Error: `" << std::setprecision(5) << summary.differences.rmsErrorRaw << "`\n";
    md << "- **Timbral / Spectral Differences (Post-Gain Match):**\n";
    md << "  - Log-Spectral Distance (LSD / Spectral RMSE): `" << std::setprecision(2) << summary.differences.logSpectralDistanceDb << " dB`\n";
    md << "  - Harmonic Profile Cosine Similarity: `" << std::setprecision(4) << summary.differences.harmonicCosineSimilarity << "`\n";
    md << "  - STFT Spectrogram Mean Delta: `" << std::setprecision(2) << summary.differences.spectrogramDeltaDb << " dB`\n";
    md << "- **Temporal, Phase & Cancellation:**\n";
    md << "  - Envelope Correlation: `" << std::setprecision(4) << summary.differences.envelopeCorrelation << "`\n";
    md << "  - Aligned Waveform Correlation: `" << summary.differences.waveformCorrelation << "`\n";
    md << "  - Mean Coherent Phase Difference: `" << std::setprecision(1) << summary.differences.meanCoherentPhaseDiffDeg << " deg`\n";
    md << "  - Cancellation Residue (Gain-Matched): `" << std::setprecision(2) << summary.differences.cancellationResidueRmsDbfs << " dBFS` (depth `"
       << summary.differences.cancellationDepthDb << " dB`" << (summary.differences.cancellationMeaningful ? ", coherent)" : ", non-coherent/free-phase)") << "\n\n";

    md << "## 6. Observations & Recommended Fixes\n\n### Observations\n";
    for (const auto& obs : summary.observations)
        md << "- " << obs << "\n";
    md << "\n### Recommended Next Corrections\n";
    if (summary.recommendations.isEmpty())
        md << "- No immediate DSP parameter adjustments flagged.\n";
    else
        for (const auto& rec : summary.recommendations)
            md << "- " << rec << "\n";

    md << "\n## 7. Generated Charts\n\n";
    for (const auto& imgName : summary.generatedFiles)
        md << "- ![" << imgName << "](./" << imgName << ")\n";

    const auto reportFile = runDir.getChildFile("REPORT.md");
    if (!reportFile.replaceWithText(md.str()))
    {
        outError = "Failed writing REPORT.md";
        return false;
    }
    summary.generatedFiles.add("REPORT.md");

    // Write metrics.json and append history.jsonl
    std::ostringstream js;
    js << "{\n"
       << "  \"timestamp\": \"" << jsonEscape(summary.timestampIso) << "\",\n"
       << "  \"testName\": \"" << jsonEscape(summary.testName) << "\",\n"
       << "  \"reportDir\": \"" << jsonEscape(runDir.getFileName()) << "\",\n"
       << "  \"referenceFile\": \"" << jsonEscape(summary.reference.info.file.getFileName()) << "\",\n"
       << "  \"recreationFile\": \"" << jsonEscape(summary.recreation.info.file.getFileName()) << "\",\n"
       << "  \"sampleRateHz\": " << summary.reference.info.sampleRate << ",\n"
       << "  \"rawRmsDiffDb\": " << summary.differences.rawRmsDiffDb << ",\n"
       << "  \"rawPeakDiffDb\": " << summary.differences.rawPeakDiffDb << ",\n"
       << "  \"latencyOffsetMs\": " << summary.differences.latencyOffsetMs << ",\n"
       << "  \"fundamentalRefHz\": " << summary.refSpectrum.fundamentalHz << ",\n"
       << "  \"fundamentalRecHz\": " << summary.recSpectrum.fundamentalHz << ",\n"
       << "  \"logSpectralDistanceDb\": " << summary.differences.logSpectralDistanceDb << ",\n"
       << "  \"harmonicCosineSimilarity\": " << summary.differences.harmonicCosineSimilarity << ",\n"
       << "  \"envelopeCorrelation\": " << summary.differences.envelopeCorrelation << ",\n"
       << "  \"waveformCorrelation\": " << summary.differences.waveformCorrelation << ",\n"
       << "  \"cancellationDepthDb\": " << summary.differences.cancellationDepthDb << "\n"
       << "}";

    const auto jsonFile = runDir.getChildFile("metrics.json");
    jsonFile.replaceWithText(js.str());
    summary.generatedFiles.add("metrics.json");

    const auto historyLine = juce::String(js.str()).replace("\n", " ") + "\n";
    reportsRootDir.getChildFile("history.jsonl").appendText(historyLine);
    return true;
}

bool ReferenceAudioLab::runComparison(const juce::File& refFile,
                                      const juce::File& recFile,
                                      const juce::File& reportsRootDir,
                                      const juce::String& testName,
                                      const juce::String& parametersNotes,
                                      bool applyLoudnessMatch,
                                      ComparisonSummary& outSummary,
                                      juce::String& outError)
{
    outSummary = ComparisonSummary {};
    outSummary.testName = testName.isNotEmpty() ? testName : (refFile.getFileNameWithoutExtension() + "_vs_" + recFile.getFileNameWithoutExtension());
    outSummary.parametersNotes = parametersNotes;
    outSummary.timestampIso = juce::Time::getCurrentTime().toISO8601(true);

    if (!loadWavFile(refFile, outSummary.reference, outError))
        return false;
    if (!loadWavFile(recFile, outSummary.recreation, outError))
        return false;

    outSummary.alignment = alignSignals(outSummary.reference, outSummary.recreation, applyLoudnessMatch);

    const double sr = outSummary.reference.info.sampleRate;
    outSummary.refSpectrum = analyzeSpectrum(outSummary.alignment.alignedRef, sr, 13);
    outSummary.recSpectrum = analyzeSpectrum(outSummary.alignment.alignedRecGainMatched, sr, 13);
    outSummary.refTemporal = analyzeTemporal(outSummary.alignment.alignedRef, sr);
    outSummary.recTemporal = analyzeTemporal(outSummary.alignment.alignedRecGainMatched, sr);
    outSummary.differences = computeDifferences(
        outSummary.reference, outSummary.recreation,
        outSummary.alignment,
        outSummary.refSpectrum, outSummary.recSpectrum,
        outSummary.refTemporal, outSummary.recTemporal);

    buildInsights(outSummary);
    return renderChartsAndWriteReport(reportsRootDir, outSummary, outError);
}

} // namespace graintable::analysis
