#include "DSP/Envelopes/ADSREnvelope.h"
#include "DSP/Filters/MultiModeFilter.h"
#include "DSP/GraintableEngine/GraintableLibrary.h"
#include "DSP/Modulators/Modulator.h"
#include "DSP/Oscillators/GraintableOscillator.h"
#include "DSP/Routing/VoiceRouter.h"
#include "DSP/Shaper/WaveShaper.h"
#include "DSP/VoiceManager/VoiceManager.h"
#include "Utilities/DSPMath.h"

#include <cmath>
#include <iostream>
#include <numeric>
#include <vector>

using namespace graintable::dsp;

namespace
{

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

float estimateFundamentalAutocorr(const std::vector<float>& buf, double sampleRate, float minHz, float maxHz)
{
    const int minLag = std::max(4, static_cast<int>(sampleRate / maxHz));
    const int maxLag = std::min(static_cast<int>(buf.size() / 2), static_cast<int>(sampleRate / minHz));

    int bestLag = minLag;
    double bestCorr = -1.0;

    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double num = 0.0;
        double denA = 0.0;
        double denB = 0.0;
        const int count = static_cast<int>(buf.size()) - lag;
        for (int i = 0; i < count; ++i)
        {
            const double a = buf[static_cast<std::size_t>(i)];
            const double b = buf[static_cast<std::size_t>(i + lag)];
            num += a * b;
            denA += a * a;
            denB += b * b;
        }
        const double corr = (denA > 1e-9 && denB > 1e-9) ? (num / std::sqrt(denA * denB)) : 0.0;
        if (corr > bestCorr)
        {
            bestCorr = corr;
            bestLag = lag;
        }
    }
    return static_cast<float>(sampleRate / static_cast<double>(bestLag));
}

float computeRMS(const std::vector<float>& buf)
{
    double sum = 0.0;
    for (float x : buf)
        sum += static_cast<double>(x) * static_cast<double>(x);
    return static_cast<float>(std::sqrt(sum / static_cast<double>(std::max<std::size_t>(1, buf.size()))));
}

float computeSpectralBrightness(const std::vector<float>& buf)
{
    double diffEnergy = 0.0;
    double totalEnergy = 0.0;
    for (std::size_t i = 1; i < buf.size(); ++i)
    {
        const double d = static_cast<double>(buf[i] - buf[i - 1]);
        diffEnergy += d * d;
        totalEnergy += static_cast<double>(buf[i]) * static_cast<double>(buf[i]);
    }
    return static_cast<float>(totalEnergy > 1e-9 ? std::sqrt(diffEnergy / totalEnergy) : 0.0);
}

void testFactoryLibrary()
{
    GraintableLibrary lib;
    check(lib.size() >= 48, "Factory library contains 48+ original Graintables");
    check(lib.findTableIndexById("analog_square") >= 16, "Factory library includes Square synth Graintable");
    check(lib.findTableIndexById("analog_square_x4") >= 16, "Factory library includes Square*4 synth Graintable");
    check(lib.findTableIndexById("analog_square_x16") >= 16, "Factory library includes Square*16 synth Graintable");
    check(lib.findTableIndexById("analog_sawtooth_x4") >= 16, "Factory library includes Sawtooth*4 synth Graintable");
    check(lib.findTableIndexById("analog_sawtooth_x16") >= 16, "Factory library includes Sawtooth*16 synth Graintable");
    check(lib.findTableIndexById("digital_vswaves") >= 16, "Factory library includes VSWaves synth Graintable");
    check(lib.findTableIndexById("tex_sweeper") >= 36, "Factory library includes Sweeper Graintable");
    check(lib.findTableIndexById("org_didgeridoo") >= 36, "Factory library includes Didgeridoo Graintable");
    check(lib.findTableIndexById("dig_vocoder_pulse") >= 36, "Factory library includes Vocoder Pulse Graintable");
    check(lib.findTableIndexById("voc_tibetan_throat") >= 36, "Factory library includes Tibetan Throat Graintable");
    check(static_cast<int>(ModCurve::NumCurves) >= 24, "Modulator supports 24+ Malstrom curve shapes");

    bool categoriesSeen[8] {};
    bool allValid = true;
    for (std::size_t t = 0; t < lib.size(); ++t)
    {
        const auto& table = lib.getTable(t);
        categoriesSeen[static_cast<int>(table.category)] = true;
        if (table.grains.size() < 16)
            allValid = false;

        for (const auto& grain : table.grains)
        {
            for (std::size_t lvl = 0; lvl < Grain::kNumMipLevels; ++lvl)
            {
                for (float s : grain.mipLevels[lvl])
                {
                    if (!std::isfinite(s) || std::abs(s) > 1.5f)
                        allValid = false;
                }
            }
        }
    }

    bool all8Categories = true;
    for (bool seen : categoriesSeen)
        all8Categories = all8Categories && seen;

    check(all8Categories, "All 8 documented timbre categories are represented");
    check(allValid, "All grains and mipmap levels are finite and bounded");
}

void testPitchIndependenceWithShiftAndMotion()
{
    GraintableLibrary lib;
    const auto& vowelTable = lib.getTable(static_cast<std::size_t>(lib.findTableIndexById("vocal_vowel_morph")));
    constexpr double sr = 48000.0;

    auto renderPitch = [&](float midiNote, float motion, float shift) -> float
    {
        GraintableOscillator osc;
        osc.setGraintable(&vowelTable);
        GraintableOscillator::Params p;
        p.index0to127 = 20.0f;
        p.motion0to1 = motion;
        p.shiftMinus1to1 = shift;
        osc.noteOn(p.index0to127, true);

        std::vector<float> buf(4096);
        for (auto& s : buf)
            s = osc.processSample(sr, midiNote, 0.0f, p);

        return estimateFundamentalAutocorr(buf, sr, 80.0f, 1000.0f);
    };

    const float fA3 = renderPitch(57.0f, 0.0f, 0.0f);
    const float fA4 = renderPitch(69.0f, 0.0f, 0.0f);
    const float fA4Motion = renderPitch(69.0f, 0.9f, 0.0f);
    const float fA4ShiftUp = renderPitch(69.0f, 0.0f, 0.65f);
    const float fA4ShiftDown = renderPitch(69.0f, 0.0f, -0.55f);

    check(std::abs(fA3 - 220.0f) < 3.0f, "Oscillator tracks A3 (220 Hz) accurately");
    check(std::abs(fA4 - 440.0f) < 5.0f, "Oscillator tracks A4 (440 Hz) accurately");
    check(std::abs(fA4Motion - 440.0f) < 6.0f, "Fundamental pitch stays invariant under fast Motion");
    check(std::abs(fA4ShiftUp - 440.0f) < 6.0f, "Fundamental pitch stays invariant under positive Shift");
    check(std::abs(fA4ShiftDown - 440.0f) < 6.0f, "Fundamental pitch stays invariant under negative Shift");
}

void testIndexMotionAndShiftBehavior()
{
    GraintableLibrary lib;
    const auto& sawTable = lib.getTable(static_cast<std::size_t>(lib.findTableIndexById("analog_warm_saw_sweep")));
    constexpr double sr = 48000.0;

    auto renderAtIndex = [&](float idx)
    {
        GraintableOscillator osc;
        osc.setGraintable(&sawTable);
        GraintableOscillator::Params p;
        p.index0to127 = idx;
        p.motion0to1 = 0.0f;
        osc.noteOn(idx, true);

        std::vector<float> buf(2048);
        for (auto& s : buf)
            s = osc.processSample(sr, 57.0f, 0.0f, p);
        return std::pair { computeSpectralBrightness(buf), osc.getCurrentGrainPosition() };
    };

    const auto [bright0, pos0] = renderAtIndex(0.0f);
    const auto [bright127, pos127] = renderAtIndex(127.0f);
    check(pos0 < 0.01f && std::abs(pos127 - static_cast<float>(sawTable.numGrains() - 1)) < 0.01f,
          "Index 0..127 maps accurately across entire grain count and stays static at Motion=0");
    check(bright127 > bright0 * 1.4f, "Index 127 produces brighter spectrum than Index 0 on Warm Saw Sweep");

    GraintableOscillator oscMotion;
    oscMotion.setGraintable(&sawTable);
    GraintableOscillator::Params pm;
    pm.index0to127 = 0.0f;
    pm.motion0to1 = 0.5f;
    oscMotion.noteOn(0.0f, true);
    for (int i = 0; i < 48000; ++i)
        (void)oscMotion.processSample(sr, 60.0f, 0.0f, pm);
    check(oscMotion.getCurrentGrainPosition() > 5.0f,
          "Motion = 0.5 advances smoothly through grains over 1 second");

    auto renderShift = [&](float shift)
    {
        GraintableOscillator osc;
        osc.setGraintable(&sawTable);
        GraintableOscillator::Params p;
        p.index0to127 = 64.0f;
        p.motion0to1 = 0.0f;
        p.shiftMinus1to1 = shift;
        osc.noteOn(p.index0to127, true);

        std::vector<float> buf(4096);
        float maxStep = 0.0f;
        for (std::size_t i = 0; i < buf.size(); ++i)
        {
            buf[i] = osc.processSample(sr, 57.0f, 0.0f, p);
            if (i > 0)
                maxStep = std::max(maxStep, std::abs(buf[i] - buf[i - 1]));
        }
        return std::pair { computeSpectralBrightness(buf), maxStep };
    };

    const auto [bNeg, stepNeg] = renderShift(-0.75f);
    const auto [bZero, stepZero] = renderShift(0.0f);
    const auto [bPos, stepPos] = renderShift(+0.75f);

    std::cout << "  [INFO] Shift brightness: neg=" << bNeg << " zero=" << bZero << " pos=" << bPos
              << " | maxStep: neg=" << stepNeg << " zero=" << stepZero << " pos=" << stepPos << "\n";

    check(bPos > bZero && bZero > bNeg, "Shift continuously scales harmonic/formant content (-0.75 < 0 < +0.75)");
    check(stepNeg < 1.5f && stepZero < 1.5f && stepPos < 1.5f,
          "Shift resampling produces smooth waveforms without discontinuity clicks");
}

void testVoiceManagerPolyphonyAndLegato()
{
    VoiceManager vm;
    vm.prepare(48000.0);

    SynthEngineParams p;
    p.polyphony = 4;
    p.legato = false;
    p.oscA.enabled = true;
    p.oscB.enabled = false;
    p.envA.attackSec = 0.002f;
    p.envA.releaseSec = 0.10f;

    for (int n = 60; n < 66; ++n)
        vm.noteOn(n, 0.9f, p);

    check(vm.getActiveVoiceCount() == 4, "Voice stealing enforces active polyphony limit (4)");

    vm.reset();
    p.polyphony = 8;
    p.legato = true;
    vm.noteOn(60, 0.8f, p);
    std::vector<float> l(1200), r(1200);
    vm.renderBlock(l.data(), r.data(), 1200, p);
    vm.noteOn(64, 0.8f, p);
    check(vm.getActiveVoiceCount() == 1, "Legato mode keeps overlapping held notes monophonic (1 voice)");

    vm.noteOff(64, p);
    vm.noteOff(60, p);
    vm.renderBlock(l.data(), r.data(), 400, p);
    vm.noteOn(67, 0.8f, p);
    check(vm.getActiveVoiceCount() == 2, "Legato mode allows separated notes to overlap polyphonically during release");
    check(computeRMS(l) > 0.01f, "VoiceManager renders audible non-zero output");
}

void testModulatorSyncAndOneShot()
{
    Modulator mod;
    constexpr double sr = 48000.0;
    mod.prepare(sr);

    ModulatorParams mp;
    mp.enabled = true;
    mp.curve = ModCurve::Sine;
    mp.sync = true;
    // Division index 8 = 1/4 beat (1 cycle per beat)
    mp.rateNorm = 8.0f / 15.0f;

    HostTempoInfo tempo { 120.0, 0.0, true };
    // At 120 BPM, 1 beat = 0.5 sec -> 1/4 beat sync = 2 Hz (24000 samples/cycle)
    const float vStart = mod.processSample(mp, tempo, 0.0);
    const float vQuarter = mod.processSample(mp, tempo, 0.25); // +0.25 beats = pi/2 -> +1.0
    const float vHalf = mod.processSample(mp, tempo, 0.50);    // +0.50 beats = pi -> ~0.0
    check(std::abs(vStart) < 0.05f && vQuarter > 0.95f && std::abs(vHalf) < 0.05f,
          "Modulator tempo sync locks accurately to host PPQ phase");

    // One Shot mode stops cleanly after completing 1 cycle
    mp.sync = false;
    mp.oneShot = true;
    mp.curve = ModCurve::OneShotExpDecay;
    mp.rateNorm = 0.75f; // fast envelope
    mod.noteOn();
    for (int i = 0; i < 48000; ++i)
        (void)mod.processSample(mp, tempo, 0.0);
    check(mod.isFinishedOneShot(), "Modulator One Shot completes cycle and stops");
}

void testMultiModeFiltersAndStability()
{
    constexpr double sr = 48000.0;
    MultiModeFilter flt;
    flt.prepare(sr);

    auto measureSineGain = [&](FilterMode mode, float cutoffHz, float res, float testFreqHz, float amp = 1.0f)
    {
        flt.reset();
        FilterParams fp;
        fp.enabled = true;
        fp.mode = mode;
        fp.freqHz = cutoffHz;
        fp.resonance = res;
        fp.kbdTracking = false;
        fp.envEnabled = false;

        std::vector<float> out(4096);
        bool finite = true;
        for (std::size_t i = 0; i < out.size(); ++i)
        {
            const float x = amp * std::sin(static_cast<float>(kTwoPi) * testFreqHz * static_cast<float>(i) / static_cast<float>(sr));
            out[i] = flt.processSample(x, fp, 60.0f, 0.0f, 0.0f);
            if (!std::isfinite(out[i]))
                finite = false;
        }
        std::vector<float> tail(out.begin() + 1024, out.end());
        return std::pair { computeRMS(tail), finite };
    };

    const auto [lpLow, lpOk1] = measureSineGain(FilterMode::LP12, 600.0f, 0.2f, 150.0f);
    const auto [lpHigh, lpOk2] = measureSineGain(FilterMode::LP12, 600.0f, 0.2f, 8000.0f);
    check(lpOk1 && lpOk2 && lpLow > lpHigh * 8.0f, "LP12 attenuates 8 kHz significantly vs 150 Hz");

    const auto [bpLow, bpOk1] = measureSineGain(FilterMode::BP12, 1000.0f, 0.6f, 80.0f);
    const auto [bpMid, bpOk2] = measureSineGain(FilterMode::BP12, 1000.0f, 0.6f, 1000.0f);
    const auto [bpHigh, bpOk3] = measureSineGain(FilterMode::BP12, 1000.0f, 0.6f, 8000.0f);
    check(bpOk1 && bpOk2 && bpOk3 && bpMid > bpLow * 3.0f && bpMid > bpHigh * 3.0f,
          "BP12 peaks at center frequency and attenuates low/high bands");

    // Comb- produces characteristic bass cut vs Comb+ (linear regime) and stays stable under high amplitude/resonance
    const auto [combPlusBass, cpOk] = measureSineGain(FilterMode::CombPlus, 1000.0f, 0.90f, 80.0f, 0.25f);
    const auto [combMinusBass, cmOk] = measureSineGain(FilterMode::CombMinus, 1000.0f, 0.90f, 80.0f, 0.25f);
    const auto [combHiAmp, cmHiOk] = measureSineGain(FilterMode::CombMinus, 500.0f, 0.99f, 80.0f, 2.5f);
    check(cpOk && cmOk && cmHiOk && combPlusBass > combMinusBass * 3.0f && combHiAmp < 3.0f,
          "Comb- causes bass attenuation vs Comb+ and stays stable under high amplitude/resonance");

    // AM mode produces ring modulation
    const auto [amDry, amOk1] = measureSineGain(FilterMode::AM, 400.0f, 0.0f, 1000.0f);
    const auto [amWet, amOk2] = measureSineGain(FilterMode::AM, 400.0f, 1.0f, 1000.0f);
    check(amOk1 && amOk2 && std::abs(amDry - 0.707f) < 0.05f && amWet > 0.2f && amWet < 0.65f,
          "AM mode blends clean vs ring-modulated signal via Resonance");
}

void testWaveShaperModesAndRouting()
{
    WaveShaper shaper;
    shaper.prepare(48000.0);

    std::vector<float> modeBrightness(static_cast<int>(ShaperMode::NumModes));
    bool allBounded = true;

    for (int m = 0; m < static_cast<int>(ShaperMode::NumModes); ++m)
    {
        shaper.reset();
        ShaperParams sp;
        sp.enabled = true;
        sp.mode = static_cast<ShaperMode>(m);
        sp.amount = 0.8f;

        std::vector<float> out(2048);
        for (std::size_t i = 0; i < out.size(); ++i)
        {
            const float x = 0.85f * std::sin(static_cast<float>(kTwoPi) * 220.0f * static_cast<float>(i) / 48000.0f);
            out[i] = shaper.processSample(x, sp);
            if (!std::isfinite(out[i]) || std::abs(out[i]) > 2.5f)
                allBounded = false;
        }
        modeBrightness[static_cast<std::size_t>(m)] = computeSpectralBrightness(out);
    }

    check(allBounded, "All 5 Shaper modes produce finite, bounded output");
    check(modeBrightness[static_cast<int>(ShaperMode::Sine)] != modeBrightness[static_cast<int>(ShaperMode::Saturate)]
          && modeBrightness[static_cast<int>(ShaperMode::Quant)] != modeBrightness[static_cast<int>(ShaperMode::Clip)]
          && modeBrightness[static_cast<int>(ShaperMode::Noise)] > modeBrightness[static_cast<int>(ShaperMode::Saturate)],
          "All 5 Shaper modes exhibit distinct spectral characteristics");

    // Verify VoiceRouter series and parallel routing
    MultiModeFilter fltA, fltB;
    fltA.prepare(48000.0);
    fltB.prepare(48000.0);
    shaper.reset();

    FilterParams fpOff;
    fpOff.enabled = false;
    ShaperParams spOff;
    spOff.enabled = false;

    // 1. Bypass both
    RoutingParams rBypass { false, false, false, false, false };
    float chA = 0.0f, chB = 0.0f;
    VoiceRouter::routeSample(0.4f, -0.7f, rBypass, spOff, fpOff, fpOff, 60.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                             shaper, fltA, fltB, chA, chB);
    check(std::abs(chA - 0.4f) < 1e-5f && std::abs(chB + 0.7f) < 1e-5f,
          "VoiceRouter bypasses Osc A -> Out A and Osc B -> Out B when filters unrouted");

    // 2. Osc A parallel to both filters
    RoutingParams rParallel { true, true, false, false, false };
    VoiceRouter::routeSample(0.5f, 0.0f, rParallel, spOff, fpOff, fpOff, 60.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                             shaper, fltA, fltB, chA, chB);
    check(std::abs(chA - 0.5f) < 1e-5f && std::abs(chB - 0.5f) < 1e-5f,
          "VoiceRouter supports Osc A routed to both filters in parallel");

    // 3. Series: Osc B -> Filter B -> Filter A -> Out A (Out B silent)
    RoutingParams rSeries { false, false, false, true, true };
    VoiceRouter::routeSample(0.0f, 0.6f, rSeries, spOff, fpOff, fpOff, 60.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                             shaper, fltA, fltB, chA, chB);
    check(std::abs(chA - 0.6f) < 1e-5f && std::abs(chB) < 1e-5f,
          "VoiceRouter supports series Filter B -> Shaper/Filter A routing");
}

} // namespace

int main()
{
    testFactoryLibrary();
    testPitchIndependenceWithShiftAndMotion();
    testIndexMotionAndShiftBehavior();
    testVoiceManagerPolyphonyAndLegato();
    testModulatorSyncAndOneShot();
    testMultiModeFiltersAndStability();
    testWaveShaperModesAndRouting();

    if (failures > 0)
    {
        std::cerr << "\nTotal failures: " << failures << "\n";
        return 1;
    }

    std::cout << "\nAll Graintable DSP (Phase 1-3) tests passed!\n";
    return 0;
}
