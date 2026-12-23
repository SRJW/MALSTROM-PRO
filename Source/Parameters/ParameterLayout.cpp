#include "Parameters/ParameterLayout.h"
#include "Parameters/ParameterIDs.h"
#include "DSP/Filters/MultiModeFilter.h"
#include "DSP/Modulators/Modulator.h"
#include "DSP/Shaper/WaveShaper.h"

namespace graintable::params
{

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout(
    const graintable::dsp::GraintableLibrary& library)
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    juce::StringArray tableChoices;
    for (const auto& name : library.getDisplayNames())
        tableChoices.add(juce::String(name));
    if (tableChoices.isEmpty())
        tableChoices.add("Analog: Warm Saw Sweep");

    juce::StringArray modCurveChoices;
    for (int i = 0; i < static_cast<int>(dsp::ModCurve::NumCurves); ++i)
        modCurveChoices.add(dsp::Modulator::getCurveName(static_cast<dsp::ModCurve>(i)));

    juce::StringArray abChoices { "A", "Both", "B" };

    juce::StringArray filterModeChoices;
    for (int i = 0; i < static_cast<int>(dsp::FilterMode::NumModes); ++i)
        filterModeChoices.add(dsp::MultiModeFilter::getModeName(static_cast<dsp::FilterMode>(i)));

    juce::StringArray shaperModeChoices;
    for (int i = 0; i < static_cast<int>(dsp::ShaperMode::NumModes); ++i)
        shaperModeChoices.add(dsp::WaveShaper::getModeName(static_cast<dsp::ShaperMode>(i)));

    const auto makeTimeRange = []()
    {
        return juce::NormalisableRange<float>(0.001f, 12.0f, 0.0001f, 0.35f);
    };

    const auto makeBipolarRange = []()
    {
        return juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f);
    };

    const auto addOscParams = [&](const juce::String& prefix,
                                  const char* idOn, const char* idTable,
                                  const char* idIndex, const char* idMotion, const char* idShift,
                                  const char* idOct, const char* idSemi, const char* idCent,
                                  const char* idVol,
                                  const char* idAtk, const char* idDec, const char* idSus, const char* idRel,
                                  bool defaultOn, int defaultTableIndex)
    {
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { idOn, 1 }, prefix + " On", defaultOn));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { idTable, 1 }, prefix + " Graintable", tableChoices,
            juce::jlimit(0, tableChoices.size() - 1, defaultTableIndex)));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idIndex, 1 }, prefix + " Index",
            juce::NormalisableRange<float>(0.0f, 127.0f, 0.01f), 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idMotion, 1 }, prefix + " Motion",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idShift, 1 }, prefix + " Shift",
            makeBipolarRange(), 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { idOct, 1 }, prefix + " Octave", -4, 4, 0));

        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID { idSemi, 1 }, prefix + " Semi", 0, 12, 0));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idCent, 1 }, prefix + " Cent",
            juce::NormalisableRange<float>(-50.0f, 50.0f, 0.1f), 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idVol, 1 }, prefix + " Volume",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.85f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idAtk, 1 }, prefix + " Attack", makeTimeRange(), 0.005f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idDec, 1 }, prefix + " Decay", makeTimeRange(), 0.35f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idSus, 1 }, prefix + " Sustain",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.8f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idRel, 1 }, prefix + " Release", makeTimeRange(), 0.30f));
    };

    addOscParams("Osc A",
                 oscAOn, oscATable, oscAIndex, oscAMotion, oscAShift,
                 oscAOct, oscASemi, oscACent, oscAVol,
                 oscAAttack, oscADecay, oscASustain, oscARelease,
                 true, 8);

    addOscParams("Osc B",
                 oscBOn, oscBTable, oscBIndex, oscBMotion, oscBShift,
                 oscBOct, oscBSemi, oscBCent, oscBVol,
                 oscBAttack, oscBDecay, oscBSustain, oscBRelease,
                 false, 0);

    // Mod A
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { modAOn, 1 }, "Mod A On", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { modACurve, 1 }, "Mod A Curve", modCurveChoices, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modARate, 1 }, "Mod A Rate", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { modASync, 1 }, "Mod A Sync", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { modAOneShot, 1 }, "Mod A One Shot", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { modATarget, 1 }, "Mod A Target", abChoices, 1));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modAPitch, 1 }, "Mod A Pitch", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modAIndex, 1 }, "Mod A Index", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modAShift, 1 }, "Mod A Shift", makeBipolarRange(), 0.0f));

    // Mod B
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { modBOn, 1 }, "Mod B On", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { modBCurve, 1 }, "Mod B Curve", modCurveChoices, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modBRate, 1 }, "Mod B Rate", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { modBSync, 1 }, "Mod B Sync", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { modBOneShot, 1 }, "Mod B One Shot", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { modBTarget, 1 }, "Mod B Target", abChoices, 1));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modBMotion, 1 }, "Mod B Motion", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modBVol, 1 }, "Mod B Volume", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modBFilter, 1 }, "Mod B Filter", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { modBModA, 1 }, "Mod B -> Mod A", makeBipolarRange(), 0.0f));

    // Filter A & Filter B
    const auto addFilterParams = [&](const juce::String& prefix,
                                     const char* idOn, const char* idMode,
                                     const char* idKbd, const char* idEnv,
                                     const char* idFreq, const char* idRes)
    {
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { idOn, 1 }, prefix + " On", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { idMode, 1 }, prefix + " Mode", filterModeChoices, 0));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { idKbd, 1 }, prefix + " Kbd", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { idEnv, 1 }, prefix + " Env", true));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idFreq, 1 }, prefix + " Freq",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 0.1f, 0.25f), 8000.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { idRes, 1 }, prefix + " Res",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.2f));
    };

    addFilterParams("Filter A", fltAOn, fltAMode, fltAKbd, fltAEnv, fltAFreq, fltARes);
    addFilterParams("Filter B", fltBOn, fltBMode, fltBKbd, fltBEnv, fltBFreq, fltBRes);

    // Filter Env
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { fenvAttack, 1 }, "Filter Env Attack", makeTimeRange(), 0.01f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { fenvDecay, 1 }, "Filter Env Decay", makeTimeRange(), 0.40f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { fenvSustain, 1 }, "Filter Env Sustain", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { fenvRelease, 1 }, "Filter Env Release", makeTimeRange(), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { fenvInvert, 1 }, "Filter Env Invert", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { fenvAmount, 1 }, "Filter Env Amount", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

    // Shaper
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { shaperOn, 1 }, "Shaper On", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { shaperMode, 1 }, "Shaper Mode", shaperModeChoices, 1));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { shaperAmt, 1 }, "Shaper Amount", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));

    // Routing
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { routeOscAToA, 1 }, "Route Osc A -> Filter A", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { routeOscAToB, 1 }, "Route Osc A -> Filter B", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { routeOscBToA, 1 }, "Route Osc B -> Filter A", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { routeOscBToB, 1 }, "Route Osc B -> Filter B", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { routeFilterBToA, 1 }, "Route Filter B -> Filter A", false));

    // Velocity Matrix
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { velLvlA, 1 }, "Vel -> Lvl A", makeBipolarRange(), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { velLvlB, 1 }, "Vel -> Lvl B", makeBipolarRange(), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { velFEnv, 1 }, "Vel -> F.Env", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { velAtk, 1 }, "Vel -> Attack", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { velShift, 1 }, "Vel -> Shift", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { velMod, 1 }, "Vel -> Mod", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { velTarget, 1 }, "Vel Target", abChoices, 1));

    // Mod Wheel Matrix
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { mwIndex, 1 }, "ModWheel -> Index", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { mwShift, 1 }, "ModWheel -> Shift", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { mwFilter, 1 }, "ModWheel -> Filter", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { mwMod, 1 }, "ModWheel -> Mod", makeBipolarRange(), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { mwTarget, 1 }, "ModWheel Target", abChoices, 1));

    // Play & Master
    params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID { playPolyphony, 1 }, "Polyphony", 1, 16, 8));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { playPorta, 1 }, "Portamento",
        juce::NormalisableRange<float>(0.0f, 2.0f, 0.001f, 0.4f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { playLegato, 1 }, "Legato", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID { playPBRange, 1 }, "Pitch Bend Range", 0, 24, 2));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { masterVol, 1 }, "Master Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.8f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { masterSpread, 1 }, "Spread",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.25f));

    return { params.begin(), params.end() };
}

} // namespace graintable::params
