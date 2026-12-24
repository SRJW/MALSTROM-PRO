#include "Presets/PresetManager.h"
#include "Parameters/ParameterIDs.h"

#include <algorithm>

namespace graintable::presets
{

namespace
{
PresetData makePreset(const char* name,
                      const char* category,
                      std::initializer_list<std::pair<const char*, float>> overrides)
{
    PresetData p;
    p.name = name;
    p.category = category;
    p.author = "Graintable Factory";
    p.isFactory = true;
    for (const auto& [k, v] : overrides)
        p.parameters[juce::String(k)] = v;
    return p;
}
} // namespace

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvts)
    : apvts_(apvts)
{
    buildFactoryPresets();
    rescanUserPresets();
}

void PresetManager::buildFactoryPresets()
{
    factoryPresets_.clear();
    factoryPresets_.reserve(25);

    using namespace graintable::params;

    // 0. Init
    factoryPresets_.push_back(makePreset("Init Graintable", "Init", {
        { oscAOn, 1.0f }, { oscATable, 8.0f }, { oscAIndex, 0.0f }, { oscAMotion, 0.5f }, { oscAShift, 0.0f },
        { oscBOn, 0.0f }, { fltAOn, 0.0f }, { fltBOn, 0.0f }, { shaperOn, 0.0f },
        { modAOn, 0.0f }, { modBOn, 0.0f }, { masterSpread, 0.25f }
    }));

    // 1. Bass — Acid Saw Graintable
    factoryPresets_.push_back(makePreset("Acid Saw Morph", "Bass", {
        { oscAOn, 1.0f }, { oscATable, 0.0f }, { oscAOct, -1.0f }, { oscAIndex, 18.0f }, { oscAMotion, 0.35f }, { oscAShift, 0.15f },
        { oscAAttack, 0.002f }, { oscADecay, 0.28f }, { oscASustain, 0.45f }, { oscARelease, 0.12f },
        { oscBOn, 1.0f }, { oscBTable, 1.0f }, { oscBOct, -2.0f }, { oscBVol, 0.65f }, { oscBIndex, 10.0f }, { oscBMotion, 0.2f },
        { shaperOn, 1.0f }, { shaperMode, 1.0f }, { shaperAmt, 0.48f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 380.0f }, { fltARes, 0.68f }, { fltAEnv, 1.0f }, { fltAKbd, 1.0f },
        { fenvAttack, 0.003f }, { fenvDecay, 0.24f }, { fenvSustain, 0.15f }, { fenvRelease, 0.15f }, { fenvAmount, 0.68f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { playPolyphony, 1.0f }, { playLegato, 1.0f }, { playPorta, 0.045f }, { masterSpread, 0.15f }
    }));

    // 2. Bass — Sub Pulse Drive
    factoryPresets_.push_back(makePreset("Sub Pulse Drive", "Bass", {
        { oscAOn, 1.0f }, { oscATable, 1.0f }, { oscAOct, -1.0f }, { oscAIndex, 35.0f }, { oscAMotion, 0.42f }, { oscAShift, -0.25f },
        { oscBOn, 1.0f }, { oscBTable, 13.0f }, { oscBOct, -2.0f }, { oscBVol, 0.75f }, { oscBMotion, 0.15f },
        { shaperOn, 1.0f }, { shaperMode, 2.0f }, { shaperAmt, 0.25f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 240.0f }, { fltARes, 0.35f }, { fenvAmount, 0.45f }, { fenvDecay, 0.18f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { playPolyphony, 1.0f }, { masterSpread, 0.10f }
    }));

    // 3. Bass — Neuro Fold Growl
    factoryPresets_.push_back(makePreset("Neuro Fold Growl", "Bass", {
        { oscAOn, 1.0f }, { oscATable, 14.0f }, { oscAOct, -1.0f }, { oscAIndex, 10.0f }, { oscAMotion, 0.65f }, { oscAShift, -0.35f },
        { oscBOn, 1.0f }, { oscBTable, 8.0f }, { oscBOct, -1.0f }, { oscBCent, 12.0f }, { oscBIndex, 40.0f }, { oscBMotion, 0.5f },
        { modAOn, 1.0f }, { modACurve, 0.0f }, { modARate, 0.45f }, { modASync, 1.0f }, { modAShift, 0.55f }, { modAIndex, 0.3f },
        { modBOn, 1.0f }, { modBCurve, 1.0f }, { modBRate, 0.53f }, { modBSync, 1.0f }, { modBFilter, 0.5f },
        { shaperOn, 1.0f }, { shaperMode, 0.0f }, { shaperAmt, 0.62f },
        { fltAOn, 1.0f }, { fltAMode, 1.0f }, { fltAFreq, 650.0f }, { fltARes, 0.58f },
        { fltBOn, 1.0f }, { fltBMode, 2.0f }, { fltBFreq, 180.0f }, { fltBRes, 0.55f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { playPolyphony, 1.0f }, { playLegato, 1.0f }, { playPorta, 0.08f }
    }));

    // 4. Vocal / Formant — Talking Choir
    factoryPresets_.push_back(makePreset("Talking Vowel Choir", "Vocal / Formant", {
        { oscAOn, 1.0f }, { oscATable, 8.0f }, { oscAIndex, 0.0f }, { oscAMotion, 0.52f }, { oscAShift, 0.1f },
        { oscAAttack, 0.18f }, { oscADecay, 0.5f }, { oscASustain, 0.9f }, { oscARelease, 0.65f },
        { oscBOn, 1.0f }, { oscBTable, 9.0f }, { oscBIndex, 64.0f }, { oscBMotion, 0.38f }, { oscBCent, -9.0f }, { oscBShift, -0.15f },
        { oscBAttack, 0.25f }, { oscBSustain, 0.9f }, { oscBRelease, 0.75f },
        { modAOn, 1.0f }, { modACurve, 0.0f }, { modARate, 0.22f }, { modAIndex, 0.35f }, { modAShift, 0.25f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 3400.0f }, { fltARes, 0.28f },
        { fltBOn, 1.0f }, { fltBMode, 0.0f }, { fltBFreq, 2800.0f }, { fltBRes, 0.32f },
        { masterSpread, 0.78f }
    }));

    // 5. Vocal / Formant — Robot Throat
    factoryPresets_.push_back(makePreset("Robot Throat Formant", "Vocal / Formant", {
        { oscAOn, 1.0f }, { oscATable, 8.0f }, { oscAOct, -1.0f }, { oscAIndex, 30.0f }, { oscAMotion, 0.0f }, { oscAShift, -0.45f },
        { modAOn, 1.0f }, { modACurve, 5.0f }, { modARate, 0.65f }, { modASync, 1.0f }, { modAIndex, 0.75f }, { modAShift, 0.35f },
        { fltAOn, 1.0f }, { fltAMode, 2.0f }, { fltAFreq, 260.0f }, { fltARes, 0.72f }, { fltAKbd, 1.0f },
        { shaperOn, 1.0f }, { shaperMode, 3.0f }, { shaperAmt, 0.35f },
        { routeOscAToA, 1.0f }, { mwShift, 0.65f }
    }));

    // 6. Vocal / Formant — Angelic Breath
    factoryPresets_.push_back(makePreset("Angelic Breath Vox", "Vocal / Formant", {
        { oscAOn, 1.0f }, { oscATable, 9.0f }, { oscAIndex, 20.0f }, { oscAMotion, 0.35f }, { oscAShift, 0.28f },
        { oscAAttack, 0.45f }, { oscASustain, 0.85f }, { oscARelease, 1.2f },
        { oscBOn, 1.0f }, { oscBTable, 7.0f }, { oscBOct, 1.0f }, { oscBVol, 0.42f }, { oscBMotion, 0.48f },
        { oscBAttack, 0.55f }, { oscBSustain, 0.7f }, { oscBRelease, 1.3f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 2400.0f }, { fltARes, 0.22f }, { fenvAmount, 0.35f }, { fenvAttack, 0.4f },
        { fltBOn, 1.0f }, { fltBMode, 1.0f }, { fltBFreq, 1800.0f }, { fltBRes, 0.35f },
        { masterSpread, 0.88f }
    }));

    // 7. Pad — Shimmering Crystal Pad
    factoryPresets_.push_back(makePreset("Shimmering Crystal Pad", "Pad", {
        { oscAOn, 1.0f }, { oscATable, 12.0f }, { oscAIndex, 12.0f }, { oscAMotion, 0.40f }, { oscAShift, 0.22f },
        { oscAAttack, 0.65f }, { oscASustain, 0.9f }, { oscARelease, 1.6f },
        { oscBOn, 1.0f }, { oscBTable, 13.0f }, { oscBIndex, 55.0f }, { oscBMotion, 0.30f }, { oscBCent, 11.0f },
        { oscBAttack, 0.80f }, { oscBSustain, 0.85f }, { oscBRelease, 1.8f },
        { modAOn, 1.0f }, { modACurve, 0.0f }, { modARate, 0.16f }, { modAShift, 0.22f }, { modAPitch, 0.015f },
        { modBOn, 1.0f }, { modBCurve, 1.0f }, { modBRate, 0.18f }, { modBFilter, 0.35f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 2200.0f }, { fltARes, 0.32f },
        { fltBOn, 1.0f }, { fltBMode, 0.0f }, { fltBFreq, 1600.0f }, { fltBRes, 0.38f },
        { masterSpread, 0.95f }
    }));

    // 8. Pad — Bowed Glass Evolution
    factoryPresets_.push_back(makePreset("Bowed Glass Evolution", "Pad", {
        { oscAOn, 1.0f }, { oscATable, 6.0f }, { oscAIndex, 8.0f }, { oscAMotion, 0.32f },
        { oscAAttack, 0.45f }, { oscASustain, 0.9f }, { oscARelease, 1.2f },
        { oscBOn, 1.0f }, { oscBTable, 5.0f }, { oscBVol, 0.55f }, { oscBOct, 1.0f }, { oscBMotion, 0.25f }, { oscBShift, -0.2f },
        { oscBAttack, 0.65f }, { oscBSustain, 0.75f }, { oscBRelease, 1.4f },
        { fltBOn, 1.0f }, { fltBMode, 2.0f }, { fltBFreq, 480.0f }, { fltBRes, 0.45f }, { fltBKbd, 1.0f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 3200.0f }, { fltARes, 0.28f },
        { masterSpread, 0.85f }
    }));

    // 9. Pad — Deep Abyss Drone
    factoryPresets_.push_back(makePreset("Deep Abyss Drone", "Pad", {
        { oscAOn, 1.0f }, { oscATable, 13.0f }, { oscAOct, -1.0f }, { oscAMotion, 0.25f }, { oscAShift, -0.35f },
        { oscAAttack, 0.9f }, { oscASustain, 0.95f }, { oscARelease, 2.2f },
        { oscBOn, 1.0f }, { oscBTable, 15.0f }, { oscBOct, -1.0f }, { oscBCent, -14.0f }, { oscBMotion, 0.32f },
        { oscBAttack, 1.1f }, { oscBSustain, 0.95f }, { oscBRelease, 2.4f },
        { modBOn, 1.0f }, { modBCurve, 6.0f }, { modBRate, 0.14f }, { modBFilter, 0.45f }, { modBMotion, 0.4f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 900.0f }, { fltARes, 0.48f },
        { fltBOn, 1.0f }, { fltBMode, 3.0f }, { fltBFreq, 320.0f }, { fltBRes, 0.62f },
        { masterSpread, 0.90f }
    }));

    // 10. Lead — Malstrom Screamer
    factoryPresets_.push_back(makePreset("Graintable Screamer", "Lead", {
        { oscAOn, 1.0f }, { oscATable, 0.0f }, { oscAIndex, 90.0f }, { oscAMotion, 0.55f }, { oscAShift, 0.2f },
        { oscBOn, 1.0f }, { oscBTable, 2.0f }, { oscBSemi, 7.0f }, { oscBVol, 0.55f }, { oscBMotion, 0.6f },
        { shaperOn, 1.0f }, { shaperMode, 1.0f }, { shaperAmt, 0.65f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 4200.0f }, { fltARes, 0.52f }, { fltAKbd, 1.0f },
        { modAOn, 1.0f }, { modACurve, 0.0f }, { modARate, 0.52f }, { modAPitch, 0.025f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { playPolyphony, 1.0f }, { playLegato, 1.0f }, { playPorta, 0.055f }, { mwFilter, 0.45f }
    }));

    // 11. Lead — Phase Distort Solo
    factoryPresets_.push_back(makePreset("Phase Distort Solo", "Lead", {
        { oscAOn, 1.0f }, { oscATable, 3.0f }, { oscAIndex, 45.0f }, { oscAMotion, 0.48f },
        { oscBOn, 1.0f }, { oscBTable, 1.0f }, { oscBCent, 8.0f }, { oscBVol, 0.6f },
        { modAOn, 1.0f }, { modACurve, 7.0f }, { modAOneShot, 1.0f }, { modARate, 0.6f }, { modAShift, 0.45f },
        { shaperOn, 1.0f }, { shaperMode, 0.0f }, { shaperAmt, 0.35f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 3600.0f }, { fltARes, 0.38f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { playPolyphony, 4.0f }, { playLegato, 1.0f }, { playPorta, 0.035f }
    }));

    // 12. Lead — RingMod Synth Brass
    factoryPresets_.push_back(makePreset("RingMod Synth Brass", "Lead", {
        { oscAOn, 1.0f }, { oscATable, 0.0f }, { oscAIndex, 80.0f }, { oscAMotion, 0.45f },
        { oscBOn, 1.0f }, { oscBTable, 4.0f }, { oscBVol, 0.50f }, { oscBMotion, 0.40f },
        { fltBOn, 1.0f }, { fltBMode, 4.0f }, { fltBFreq, 330.0f }, { fltBRes, 0.35f }, { fltBKbd, 1.0f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 1200.0f }, { fltARes, 0.30f }, { fenvAmount, 0.55f }, { fenvAttack, 0.04f }, { fenvDecay, 0.35f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { masterSpread, 0.62f }
    }));

    // 13. Pluck — Comb Karplus String
    factoryPresets_.push_back(makePreset("Comb Pluck String", "Pluck", {
        { oscAOn, 1.0f }, { oscATable, 10.0f }, { oscAIndex, 24.0f }, { oscAMotion, 0.7f },
        { oscAAttack, 0.001f }, { oscADecay, 0.09f }, { oscASustain, 0.0f }, { oscARelease, 0.12f },
        { fltAOn, 1.0f }, { fltAMode, 2.0f }, { fltAFreq, 261.63f }, { fltARes, 0.88f }, { fltAKbd, 1.0f }, { fltAEnv, 0.0f },
        { oscBOn, 1.0f }, { oscBTable, 6.0f }, { oscBVol, 0.45f }, { oscBAttack, 0.001f }, { oscBDecay, 0.25f }, { oscBSustain, 0.0f },
        { fltBOn, 1.0f }, { fltBMode, 0.0f }, { fltBFreq, 2200.0f }, { fltBRes, 0.25f }, { fenvAmount, 0.4f }, { fenvDecay, 0.2f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { masterSpread, 0.45f }
    }));

    // 14. Pluck — Metallic Kalimbaphone
    factoryPresets_.push_back(makePreset("Metallic Kalimbaphone", "Pluck", {
        { oscAOn, 1.0f }, { oscATable, 5.0f }, { oscAIndex, 15.0f }, { oscAMotion, 0.65f },
        { oscAAttack, 0.001f }, { oscADecay, 0.48f }, { oscASustain, 0.0f }, { oscARelease, 0.5f },
        { oscBOn, 1.0f }, { oscBTable, 4.0f }, { oscBOct, 1.0f }, { oscBVol, 0.55f },
        { oscBAttack, 0.001f }, { oscBDecay, 0.30f }, { oscBSustain, 0.0f }, { oscBRelease, 0.4f },
        { fltAOn, 1.0f }, { fltAMode, 3.0f }, { fltAFreq, 520.0f }, { fltARes, 0.65f }, { fltAKbd, 1.0f },
        { fltBOn, 1.0f }, { fltBMode, 0.0f }, { fltBFreq, 4500.0f }, { fltBRes, 0.2f },
        { masterSpread, 0.58f }
    }));

    // 15. Pluck — Reed Percussive Zap
    factoryPresets_.push_back(makePreset("Reed Percussive Zap", "Pluck", {
        { oscAOn, 1.0f }, { oscATable, 7.0f }, { oscAIndex, 5.0f }, { oscAMotion, 0.8f },
        { oscAAttack, 0.001f }, { oscADecay, 0.28f }, { oscASustain, 0.0f }, { oscARelease, 0.2f },
        { modAOn, 1.0f }, { modACurve, 7.0f }, { modAOneShot, 1.0f }, { modARate, 0.72f }, { modAPitch, 0.35f }, { modAShift, 0.5f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 900.0f }, { fltARes, 0.55f }, { fenvAmount, 0.7f }, { fenvDecay, 0.16f },
        { shaperOn, 1.0f }, { shaperMode, 1.0f }, { shaperAmt, 0.32f }
    }));

    // 16. Keys — Digital FM Electric
    factoryPresets_.push_back(makePreset("Digital FM Tines", "Keys", {
        { oscAOn, 1.0f }, { oscATable, 3.0f }, { oscAIndex, 28.0f }, { oscAMotion, 0.38f }, { oscAShift, 0.12f },
        { oscAAttack, 0.002f }, { oscADecay, 0.95f }, { oscASustain, 0.22f }, { oscARelease, 0.55f },
        { oscBOn, 1.0f }, { oscBTable, 12.0f }, { oscBOct, 1.0f }, { oscBVol, 0.38f }, { oscBMotion, 0.2f },
        { oscBAttack, 0.001f }, { oscBDecay, 0.22f }, { oscBSustain, 0.0f }, { oscBRelease, 0.25f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 2600.0f }, { fltARes, 0.18f }, { fenvAmount, 0.35f }, { fenvDecay, 0.4f },
        { masterSpread, 0.52f }, { velLvlA, 0.65f }, { velFEnv, 0.5f }
    }));

    // 17. Keys — Lo-Fi Quantized Organ
    factoryPresets_.push_back(makePreset("Lo-Fi Quantized Organ", "Keys", {
        { oscAOn, 1.0f }, { oscATable, 2.0f }, { oscAIndex, 50.0f }, { oscAMotion, 0.25f },
        { oscBOn, 1.0f }, { oscBTable, 1.0f }, { oscBOct, 1.0f }, { oscBSemi, 7.0f }, { oscBVol, 0.45f },
        { shaperOn, 1.0f }, { shaperMode, 3.0f }, { shaperAmt, 0.45f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 3400.0f }, { fltARes, 0.25f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f }
    }));

    // 18. Keys — Glass Harpsichord
    factoryPresets_.push_back(makePreset("Glass Harpsichord", "Keys", {
        { oscAOn, 1.0f }, { oscATable, 12.0f }, { oscAIndex, 70.0f }, { oscAMotion, 0.45f }, { oscAShift, 0.4f },
        { oscAAttack, 0.001f }, { oscADecay, 0.65f }, { oscASustain, 0.12f }, { oscARelease, 0.4f },
        { oscBOn, 1.0f }, { oscBTable, 5.0f }, { oscBVol, 0.5f }, { oscBDecay, 0.45f }, { oscBSustain, 0.08f },
        { fltBOn, 1.0f }, { fltBMode, 3.0f }, { fltBFreq, 900.0f }, { fltBRes, 0.52f }, { fltBKbd, 1.0f },
        { masterSpread, 0.68f }
    }));

    // 19. Rhythmic / Arp — Synced Grain Stepper
    factoryPresets_.push_back(makePreset("Synced Grain Stepper", "Rhythmic / Arp", {
        { oscAOn, 1.0f }, { oscATable, 2.0f }, { oscAIndex, 10.0f }, { oscAMotion, 0.0f },
        { oscBOn, 1.0f }, { oscBTable, 8.0f }, { oscBOct, -1.0f }, { oscBMotion, 0.35f },
        { modAOn, 1.0f }, { modACurve, 4.0f }, { modASync, 1.0f }, { modARate, 11.0f / 15.0f }, { modAIndex, 0.65f }, { modAShift, 0.35f },
        { modBOn, 1.0f }, { modBCurve, 3.0f }, { modBSync, 1.0f }, { modBRate, 8.0f / 15.0f }, { modBFilter, 0.6f }, { modBVol, 0.4f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 1100.0f }, { fltARes, 0.62f },
        { fltBOn, 1.0f }, { fltBMode, 1.0f }, { fltBFreq, 1500.0f }, { fltBRes, 0.58f },
        { masterSpread, 0.72f }
    }));

    // 20. Rhythmic / Arp — Triplet Shaper Gate
    factoryPresets_.push_back(makePreset("Triplet Shaper Gate", "Rhythmic / Arp", {
        { oscAOn, 1.0f }, { oscATable, 0.0f }, { oscAIndex, 64.0f }, { oscAMotion, 0.55f },
        { oscBOn, 1.0f }, { oscBTable, 14.0f }, { oscBVol, 0.7f }, { oscBMotion, 0.6f },
        { modBOn, 1.0f }, { modBCurve, 3.0f }, { modBSync, 1.0f }, { modBRate, 12.0f / 15.0f }, { modBVol, 0.85f }, { modBFilter, 0.55f },
        { shaperOn, 1.0f }, { shaperMode, 2.0f }, { shaperAmt, 0.45f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 1400.0f }, { fltARes, 0.55f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f }
    }));

    // 21. Rhythmic / Arp — One-Shot Bell Morph
    factoryPresets_.push_back(makePreset("One-Shot Bell Morph", "Rhythmic / Arp", {
        { oscAOn, 1.0f }, { oscATable, 4.0f }, { oscAIndex, 0.0f }, { oscAMotion, 0.5f },
        { modAOn, 1.0f }, { modACurve, 9.0f }, { modAOneShot, 1.0f }, { modARate, 0.45f }, { modAShift, 0.65f }, { modAIndex, 0.5f },
        { modBOn, 1.0f }, { modBCurve, 7.0f }, { modBOneShot, 1.0f }, { modBRate, 0.40f }, { modBFilter, 0.6f },
        { fltAOn, 1.0f }, { fltAMode, 1.0f }, { fltAFreq, 1600.0f }, { fltARes, 0.45f },
        { masterSpread, 0.4f }
    }));

    // 22. SFX / Textures — Spectral Alien Swarm
    factoryPresets_.push_back(makePreset("Spectral Alien Swarm", "SFX / Textures", {
        { oscAOn, 1.0f }, { oscATable, 15.0f }, { oscAIndex, 20.0f }, { oscAMotion, 0.72f }, { oscAShift, 0.35f },
        { oscBOn, 1.0f }, { oscBTable, 11.0f }, { oscBVol, 0.65f }, { oscBMotion, 0.85f }, { oscBShift, -0.4f },
        { modAOn, 1.0f }, { modACurve, 6.0f }, { modARate, 0.58f }, { modAPitch, 0.25f }, { modAShift, 0.75f },
        { modBOn, 1.0f }, { modBCurve, 5.0f }, { modBRate, 0.62f }, { modBModA, 0.7f }, { modBFilter, 0.65f },
        { fltAOn, 1.0f }, { fltAMode, 4.0f }, { fltAFreq, 210.0f }, { fltARes, 0.62f },
        { fltBOn, 1.0f }, { fltBMode, 2.0f }, { fltBFreq, 620.0f }, { fltBRes, 0.78f },
        { shaperOn, 1.0f }, { shaperMode, 4.0f }, { shaperAmt, 0.22f },
        { masterSpread, 1.0f }
    }));

    // 23. SFX / Textures — Parallel Filter Sci-Fi
    factoryPresets_.push_back(makePreset("Parallel Filter Sci-Fi", "SFX / Textures", {
        { oscAOn, 1.0f }, { oscATable, 14.0f }, { oscAIndex, 40.0f }, { oscAMotion, 0.65f },
        { oscBOn, 0.0f },
        { shaperOn, 1.0f }, { shaperMode, 0.0f }, { shaperAmt, 0.58f },
        { fltAOn, 1.0f }, { fltAMode, 1.0f }, { fltAFreq, 1100.0f }, { fltARes, 0.75f },
        { fltBOn, 1.0f }, { fltBMode, 3.0f }, { fltBFreq, 340.0f }, { fltBRes, 0.82f },
        { routeOscAToA, 1.0f }, { routeOscAToB, 1.0f }, { routeOscBToB, 0.0f }, { routeFilterBToA, 0.0f },
        { modBOn, 1.0f }, { modBCurve, 0.0f }, { modBRate, 0.35f }, { modBFilter, 0.7f },
        { masterSpread, 0.92f }
    }));

    // 24. SFX / Textures — Crackle Cyber Storm
    factoryPresets_.push_back(makePreset("Crackle Cyber Storm", "SFX / Textures", {
        { oscAOn, 1.0f }, { oscATable, 11.0f }, { oscAOct, -1.0f }, { oscAMotion, 0.9f }, { oscAShift, -0.55f },
        { oscBOn, 1.0f }, { oscBTable, 10.0f }, { oscBMotion, 0.75f }, { oscBShift, 0.45f },
        { shaperOn, 1.0f }, { shaperMode, 4.0f }, { shaperAmt, 0.38f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 1900.0f }, { fltARes, 0.68f },
        { fenvAmount, 0.75f }, { fenvInvert, 1.0f }, { fenvDecay, 0.85f },
        { masterSpread, 0.85f }
    }));

    // 25. Lead — Square*4 Classic Lead (uses table 16: Analog Square*4)
    factoryPresets_.push_back(makePreset("Square*4 Classic Lead", "Lead / Sync", {
        { oscAOn, 1.0f }, { oscATable, 16.0f }, { oscAIndex, 16.0f }, { oscAMotion, 0.56f }, { oscAShift, 0.08f },
        { oscBOn, 1.0f }, { oscBTable, 17.0f }, { oscBIndex, 28.0f }, { oscBMotion, 0.44f }, { oscBCent, 7.0f }, { oscBVol, 0.55f },
        { shaperOn, 1.0f }, { shaperMode, 1.0f }, { shaperAmt, 0.30f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 2600.0f }, { fltARes, 0.42f }, { fltAKbd, 1.0f },
        { fenvAmount, 0.50f }, { fenvDecay, 0.32f }, { fenvSustain, 0.35f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { masterSpread, 0.65f }
    }));

    // 26. Pad — Sawtooth*4 Supersaw Pad (uses table 17 & 23)
    factoryPresets_.push_back(makePreset("Sawtooth*4 Ensemble", "Pad / Atmospheric", {
        { oscAOn, 1.0f }, { oscATable, 17.0f }, { oscAIndex, 12.0f }, { oscAMotion, 0.55f },
        { oscAAttack, 0.25f }, { oscADecay, 0.8f }, { oscASustain, 0.88f }, { oscARelease, 0.85f },
        { oscBOn, 1.0f }, { oscBTable, 23.0f }, { oscBOct, 1.0f }, { oscBVol, 0.50f }, { oscBCent, -9.0f }, { oscBMotion, 0.48f },
        { oscBAttack, 0.35f }, { oscBSustain, 0.85f }, { oscBRelease, 0.95f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 1800.0f }, { fltARes, 0.25f },
        { fltBOn, 1.0f }, { fltBMode, 0.0f }, { fltBFreq, 3200.0f }, { fltBRes, 0.20f },
        { masterSpread, 0.88f }
    }));

    // 27. Bass — Hard Sync Graintable (uses table 22: Digital Hard Sync & 21: Sub Bass)
    factoryPresets_.push_back(makePreset("Hard Sync Cutter", "Bass", {
        { oscAOn, 1.0f }, { oscATable, 22.0f }, { oscAIndex, 24.0f }, { oscAMotion, 0.68f }, { oscAShift, 0.15f },
        { oscBOn, 1.0f }, { oscBTable, 21.0f }, { oscBOct, -1.0f }, { oscBVol, 0.72f }, { oscBMotion, 0.25f },
        { shaperOn, 1.0f }, { shaperMode, 2.0f }, { shaperAmt, 0.32f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 950.0f }, { fltARes, 0.54f },
        { fenvAmount, 0.60f }, { fenvDecay, 0.22f }, { fenvSustain, 0.20f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { masterSpread, 0.22f }
    }));

    // 28. Keys — Organ*4 Drawbar (uses table 24: Digital Organ*4)
    factoryPresets_.push_back(makePreset("Organ*4 Drawbar", "Keys / Synth", {
        { oscAOn, 1.0f }, { oscATable, 24.0f }, { oscAIndex, 20.0f }, { oscAMotion, 0.48f },
        { oscBOn, 1.0f }, { oscBTable, 19.0f }, { oscBOct, 1.0f }, { oscBVol, 0.38f }, { oscBMotion, 0.35f },
        { modAOn, 1.0f }, { modACurve, 0.0f }, { modARate, 0.48f }, { modAPitch, 0.04f }, { modAIndex, 0.15f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 4200.0f }, { fltARes, 0.18f },
        { masterSpread, 0.58f }
    }));

    // 29. Pluck — Harp & Chime (uses table 28: Organic Pluck Harp & 27: Crystal Chime)
    factoryPresets_.push_back(makePreset("Harp & Chime Pluck", "Pluck / Mallet", {
        { oscAOn, 1.0f }, { oscATable, 28.0f }, { oscAIndex, 0.0f }, { oscAMotion, 0.72f },
        { oscAAttack, 0.001f }, { oscADecay, 0.55f }, { oscASustain, 0.05f }, { oscARelease, 0.42f },
        { oscBOn, 1.0f }, { oscBTable, 27.0f }, { oscBOct, 1.0f }, { oscBVol, 0.42f }, { oscBMotion, 0.65f },
        { oscBAttack, 0.001f }, { oscBDecay, 0.42f }, { oscBSustain, 0.0f }, { oscBRelease, 0.35f },
        { masterSpread, 0.70f }
    }));

    // 30. Pad — Sweeper Pad (uses table 36: Sweeper & 34: Sawtooth*16)
    factoryPresets_.push_back(makePreset("Sweeper Pad", "Pad / Atmospheric", {
        { oscAOn, 1.0f }, { oscATable, 36.0f }, { oscAIndex, 10.0f }, { oscAMotion, 0.42f }, { oscAShift, 0.12f },
        { oscAAttack, 0.35f }, { oscADecay, 0.9f }, { oscASustain, 0.85f }, { oscARelease, 1.1f },
        { oscBOn, 1.0f }, { oscBTable, 34.0f }, { oscBVol, 0.46f }, { oscBMotion, 0.36f }, { oscBCent, -8.0f },
        { oscBAttack, 0.42f }, { oscBSustain, 0.80f }, { oscBRelease, 1.15f },
        { modBOn, 1.0f }, { modBCurve, 0.0f }, { modBRate, 0.18f }, { modBFilter, 0.42f }, { modBMotion, 0.28f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 1950.0f }, { fltARes, 0.38f },
        { fltBOn, 1.0f }, { fltBMode, 1.0f }, { fltBFreq, 1450.0f }, { fltBRes, 0.32f },
        { routeOscAToA, 1.0f }, { routeOscBToB, 1.0f }, { routeFilterBToA, 1.0f },
        { masterSpread, 0.85f }
    }));

    // 31. FX — Didgeridoo Drone (uses table 37: Didgeridoo & 43: Tibetan Throat)
    factoryPresets_.push_back(makePreset("Didgeridoo Drone", "FX / Motion", {
        { oscAOn, 1.0f }, { oscATable, 37.0f }, { oscAOct, -1.0f }, { oscAIndex, 18.0f }, { oscAMotion, 0.54f },
        { oscBOn, 1.0f }, { oscBTable, 43.0f }, { oscBOct, -1.0f }, { oscBVol, 0.48f }, { oscBMotion, 0.40f },
        { modAOn, 1.0f }, { modACurve, 6.0f }, { modARate, 0.32f }, { modAIndex, 0.35f }, { modAShift, 0.28f },
        { shaperOn, 1.0f }, { shaperMode, 1.0f }, { shaperAmt, 0.38f },
        { fltAOn, 1.0f }, { fltAMode, 2.0f }, { fltAFreq, 420.0f }, { fltARes, 0.48f },
        { masterSpread, 0.45f }
    }));

    // 32. Lead — Vocoder Pulse Lead (uses table 42: Vocoder Pulse & 30: Square + Gate16th mod)
    factoryPresets_.push_back(makePreset("Vocoder Pulse Lead", "Lead", {
        { oscAOn, 1.0f }, { oscATable, 42.0f }, { oscAIndex, 16.0f }, { oscAMotion, 0.58f }, { oscAShift, 0.14f },
        { oscBOn, 1.0f }, { oscBTable, 30.0f }, { oscBOct, -1.0f }, { oscBVol, 0.52f },
        { modAOn, 1.0f }, { modACurve, 17.0f }, { modASync, 1.0f }, { modARate, 10.0f / 15.0f }, { modAShift, 0.45f }, { modAIndex, 0.50f },
        { fltAOn, 1.0f }, { fltAMode, 1.0f }, { fltAFreq, 1650.0f }, { fltARes, 0.52f }, { fltAKbd, 1.0f },
        { masterSpread, 0.62f }
    }));

    // 33. Vocal — Tibetan Throat Choir (uses table 43: Tibetan Throat & 44: Male Choir)
    factoryPresets_.push_back(makePreset("Tibetan Throat Choir", "Vocal / Choir", {
        { oscAOn, 1.0f }, { oscATable, 43.0f }, { oscAIndex, 20.0f }, { oscAMotion, 0.44f },
        { oscAAttack, 0.22f }, { oscADecay, 0.70f }, { oscASustain, 0.90f }, { oscARelease, 0.85f },
        { oscBOn, 1.0f }, { oscBTable, 44.0f }, { oscBVol, 0.78f }, { oscBMotion, 0.48f }, { oscBCent, 5.0f },
        { oscBAttack, 0.28f }, { oscBSustain, 0.88f }, { oscBRelease, 0.90f },
        { fltAOn, 1.0f }, { fltAMode, 0.0f }, { fltAFreq, 2400.0f }, { fltARes, 0.28f },
        { masterSpread, 0.74f }
    }));
}

juce::File PresetManager::getUserPresetsDirectory() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("GraintableAudio")
                   .getChildFile("Graintable Synthesizer")
                   .getChildFile("Presets");
    return dir;
}

void PresetManager::rescanUserPresets()
{
    presets_ = factoryPresets_;

    const auto userDir = getUserPresetsDirectory();
    if (userDir.isDirectory())
    {
        auto files = userDir.findChildFiles(juce::File::findFiles, true, "*.gtpreset");
        files.sort();
        for (const auto& file : files)
        {
            PresetData loaded;
            if (deserializePresetFromJson(file.loadFileAsString(), loaded))
            {
                loaded.sourceFile = file;
                loaded.isFactory = false;
                presets_.push_back(std::move(loaded));
            }
        }
    }
}

const PresetData& PresetManager::getPreset(int index) const
{
    if (presets_.empty())
    {
        static const PresetData fallback;
        return fallback;
    }
    return presets_[static_cast<std::size_t>(std::clamp(index, 0, static_cast<int>(presets_.size()) - 1))];
}

void PresetManager::setCurrentPresetMeta(const juce::String& name, const juce::String& category)
{
    currentName_ = name.isNotEmpty() ? name : "Custom";
    currentCategory_ = category.isNotEmpty() ? category : "User";
}

void PresetManager::initPatch()
{
    loadPreset(0);
}

void PresetManager::loadPreset(int index)
{
    if (presets_.empty())
        return;

    currentIndex_ = std::clamp(index, 0, static_cast<int>(presets_.size()) - 1);
    const auto& preset = presets_[static_cast<std::size_t>(currentIndex_)];
    applyPreset(preset);
}

void PresetManager::applyPreset(const PresetData& preset)
{
    // Reset all parameters to defaults first so omitted keys start clean
    for (auto* param : apvts_.processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
            ranged->setValueNotifyingHost(ranged->getDefaultValue());
    }

    for (const auto& [paramId, rawVal] : preset.parameters)
    {
        if (auto* ranged = apvts_.getParameter(paramId))
            ranged->setValueNotifyingHost(ranged->convertTo0to1(rawVal));
    }

    currentName_ = preset.name;
    currentCategory_ = preset.category;
}

PresetData PresetManager::captureCurrentAsPreset(const juce::String& name,
                                                 const juce::String& category) const
{
    PresetData p;
    p.name = name.isNotEmpty() ? name : "Untitled Preset";
    p.category = category.isNotEmpty() ? category : "User";
    p.author = "User";
    p.isFactory = false;

    for (auto* param : apvts_.processor.getParameters())
    {
        if (auto* paramWithID = dynamic_cast<juce::AudioProcessorParameterWithID*>(param))
        {
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
                p.parameters[paramWithID->paramID] = ranged->convertFrom0to1(ranged->getValue());
        }
    }
    return p;
}

juce::String PresetManager::serializePresetToJson(const PresetData& preset) const
{
    auto* root = new juce::DynamicObject();
    root->setProperty("format", "GraintableSynthPreset");
    root->setProperty("version", 1);
    root->setProperty("name", preset.name);
    root->setProperty("category", preset.category);
    root->setProperty("author", preset.author);

    auto* paramObj = new juce::DynamicObject();
    for (const auto& [k, v] : preset.parameters)
        paramObj->setProperty(juce::Identifier(k), static_cast<double>(v));

    root->setProperty("parameters", juce::var(paramObj));
    return juce::JSON::toString(juce::var(root), false);
}

bool PresetManager::deserializePresetFromJson(const juce::String& jsonText, PresetData& outPreset)
{
    const auto parsed = juce::JSON::parse(jsonText);
    const auto* obj = parsed.getDynamicObject();
    if (obj == nullptr)
        return false;

    if (obj->getProperty("format").toString() != "GraintableSynthPreset")
        return false;

    outPreset.name = obj->getProperty("name").toString();
    if (outPreset.name.isEmpty())
        outPreset.name = "Unnamed";
    outPreset.category = obj->getProperty("category").toString();
    if (outPreset.category.isEmpty())
        outPreset.category = "User";
    outPreset.author = obj->getProperty("author").toString();

    outPreset.parameters.clear();
    if (const auto* paramObj = obj->getProperty("parameters").getDynamicObject())
    {
        for (const auto& prop : paramObj->getProperties())
            outPreset.parameters[prop.name.toString()] = static_cast<float>(static_cast<double>(prop.value));
    }

    return !outPreset.parameters.empty();
}

bool PresetManager::savePresetToFile(const juce::File& file,
                                     const juce::String& name,
                                     const juce::String& category)
{
    if (file == juce::File())
        return false;

    file.getParentDirectory().createDirectory();
    const auto preset = captureCurrentAsPreset(name, category);
    const auto json = serializePresetToJson(preset);
    if (!file.replaceWithText(json))
        return false;

    currentName_ = preset.name;
    currentCategory_ = preset.category;
    rescanUserPresets();

    for (int i = 0; i < getNumPresets(); ++i)
    {
        if (presets_[static_cast<std::size_t>(i)].sourceFile == file)
        {
            currentIndex_ = i;
            break;
        }
    }
    return true;
}

bool PresetManager::loadPresetFromFile(const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    PresetData loaded;
    if (!deserializePresetFromJson(file.loadFileAsString(), loaded))
        return false;

    loaded.sourceFile = file;
    applyPreset(loaded);
    return true;
}

bool PresetManager::exportFactoryPresetsToDirectory(const juce::File& directory) const
{
    if (!directory.createDirectory())
        return false;

    bool allOk = true;
    for (std::size_t i = 0; i < factoryPresets_.size(); ++i)
    {
        const auto& preset = factoryPresets_[i];
        const auto safeName = juce::File::createLegalFileName(
            juce::String::formatted("%02zu_%s_%s.gtpreset",
                                    i,
                                    preset.category.toRawUTF8(),
                                    preset.name.toRawUTF8()));
        const auto target = directory.getChildFile(safeName);
        if (!target.replaceWithText(serializePresetToJson(preset)))
            allOk = false;
    }
    return allOk;
}

} // namespace graintable::presets
