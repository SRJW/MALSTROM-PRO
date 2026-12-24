#include "PluginEditor/GraintableSynthEditor.h"
#include "DSP/Filters/MultiModeFilter.h"
#include "DSP/Modulators/Modulator.h"
#include "DSP/Shaper/WaveShaper.h"
#include "Parameters/ParameterIDs.h"

namespace graintable
{

namespace
{
juce::StringArray getFilterModeNames()
{
    juce::StringArray arr;
    for (int i = 0; i < static_cast<int>(dsp::FilterMode::NumModes); ++i)
    {
        auto s = juce::String(dsp::MultiModeFilter::getModeName(static_cast<dsp::FilterMode>(i))).toLowerCase();
        s = s.replace(" ", "");
        arr.add(s);
    }
    return arr;
}

juce::StringArray getShaperModeNames()
{
    juce::StringArray arr;
    for (int i = 0; i < static_cast<int>(dsp::ShaperMode::NumModes); ++i)
        arr.add(juce::String(dsp::WaveShaper::getModeName(static_cast<dsp::ShaperMode>(i))).toLowerCase());
    return arr;
}

ui::NormRect shiftY(ui::NormRect r, float dyPx) noexcept
{
    return { r.nx, r.ny + dyPx / static_cast<float>(ui::spec::kDesignHeight), r.nw, r.nh };
}
} // namespace

// ==============================================================================
// ContentRoot
// ==============================================================================
GraintableSynthEditor::ContentRoot::ContentRoot(GraintableSynthProcessor& proc,
                                                std::function<void(bool)> onToggleKeyboard)
    : processor_(proc),
      apvts_(proc.getAPVTS()),
      onToggleKeyboard_(std::move(onToggleKeyboard)),
      dispPreset_(proc),
      selVelTarget_(apvts_, params::velTarget, "Velocity target (A, Both, or B)"),
      selMWTarget_(apvts_, params::mwTarget, "Mod Wheel target (A, Both, or B)"),
      dispModA_(ui::CustomDisplay::Style::ModCurveCRT, apvts_, params::modACurve, "", 0, 0, "Mod A Curve (24 Malstrom shapes)"),
      dispModB_(ui::CustomDisplay::Style::ModCurveCRT, apvts_, params::modBCurve, "", 0, 0, "Mod B Curve (24 Malstrom shapes)"),
      selModATarget_(apvts_, params::modATarget, "Mod A target (A, Both, or B)"),
      selModBTarget_(apvts_, params::modBTarget, "Mod B target (A, Both, or B)"),
      envFilterEnv_(apvts_, params::fenvAttack, params::fenvDecay, params::fenvSustain, params::fenvRelease, "Filter Env"),
      dispOscA_(apvts_, proc.getVoiceManager().getLibrary(), params::oscATable, params::oscAIndex),
      dispOscB_(apvts_, proc.getVoiceManager().getLibrary(), params::oscBTable, params::oscBIndex),
      envOscA_(apvts_, params::oscAAttack, params::oscADecay, params::oscASustain, params::oscARelease, "Osc A"),
      envOscB_(apvts_, params::oscBAttack, params::oscBDecay, params::oscBSustain, params::oscBRelease, "Osc B"),
      selShaperMode_(apvts_, params::shaperMode, getShaperModeNames(), "Shaper Waveshaping Mode"),
      selFltAMode_(apvts_, params::fltAMode, getFilterModeNames(), "Filter A Mode"),
      selFltBMode_(apvts_, params::fltBMode, getFilterModeNames(), "Filter B Mode"),
      keyboardComp_(proc.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    auto makeKnob = [this](const char* id, const juce::String& lbl, const juce::String& tip,
                           bool bipolar, ui::KnobColor col, float dialPx)
    {
        auto k = std::make_unique<ui::CustomKnob>(apvts_, id, lbl, tip, bipolar, col, dialPx);
        addAndMakeVisible(*k);
        return k;
    };

    // Header
    addAndMakeVisible(dispPreset_);
    btnPresetUp_.setOnClick([this]() { stepPreset(-1); });
    btnPresetDown_.setOnClick([this]() { stepPreset(+1); });
    btnPresetLoad_.setOnClick([this]() { loadPresetDialog(); });
    btnPresetSave_.setOnClick([this]() { savePresetDialog(); });
    for (auto* b : { &btnPresetUp_, &btnPresetDown_, &btnPresetLoad_, &btnPresetSave_ })
        addAndMakeVisible(*b);

    btnKeysToggle_.setOnClick([this]()
    {
        if (onToggleKeyboard_)
            onToggleKeyboard_(!keyboardVisible_);
    });
    addAndMakeVisible(btnKeysToggle_);

    // Play / Velocity / Mod Wheel
    dispPoly_ = std::make_unique<ui::CustomDisplay>(
        ui::CustomDisplay::Style::NumericSpinner, apvts_, params::playPolyphony, "polyphony", 1, 16, "Maximum Polyphony (1-16)");
    dispPBRange_ = std::make_unique<ui::CustomDisplay>(
        ui::CustomDisplay::Style::NumericSpinner, apvts_, params::playPBRange, "range", 0, 24, "Pitch Bend Range (0-24 st)");
    addAndMakeVisible(*dispPoly_);
    addAndMakeVisible(*dispPBRange_);

    kPorta_ = makeKnob(params::playPorta, "portamento", "Portamento pitch glide", false, ui::KnobColor::Cream, 26.0f);
    wheelPB_.setWheelCallback([&proc](float v) { proc.setPitchBendFromUI(v); });
    wheelMod_.setWheelCallback([&proc](float v) { proc.setModWheelFromUI(v); });
    addAndMakeVisible(wheelPB_);
    addAndMakeVisible(wheelMod_);

    btnLegato_.bindToggle(apvts_, params::playLegato);
    addAndMakeVisible(btnLegato_);
    addAndMakeVisible(ledNoteOn_);

    kVelLvlA_  = makeKnob(params::velLvlA, "lvl:A", "Velocity to Osc A Level", true, ui::KnobColor::Cream, 24.0f);
    kVelLvlB_  = makeKnob(params::velLvlB, "lvl:B", "Velocity to Osc B Level", true, ui::KnobColor::Cream, 24.0f);
    kVelFEnv_  = makeKnob(params::velFEnv, "f.env", "Velocity to Filter Envelope", true, ui::KnobColor::Cream, 24.0f);
    kVelAtk_   = makeKnob(params::velAtk, "atk", "Velocity to Attack", true, ui::KnobColor::Cream, 24.0f);
    kVelShift_ = makeKnob(params::velShift, "shift", "Velocity to Shift", true, ui::KnobColor::Cream, 24.0f);
    kVelMod_   = makeKnob(params::velMod, "mod", "Velocity to Modulator", true, ui::KnobColor::Cream, 24.0f);
    addAndMakeVisible(selVelTarget_);

    kMWIndex_  = makeKnob(params::mwIndex, "index", "Mod Wheel to Index", true, ui::KnobColor::Cream, 24.0f);
    kMWShift_  = makeKnob(params::mwShift, "shift", "Mod Wheel to Shift", true, ui::KnobColor::Cream, 24.0f);
    kMWFilter_ = makeKnob(params::mwFilter, "filter", "Mod Wheel to Filter", true, ui::KnobColor::Cream, 24.0f);
    kMWMod_    = makeKnob(params::mwMod, "mod", "Mod Wheel to Modulator", true, ui::KnobColor::Cream, 24.0f);
    addAndMakeVisible(selMWTarget_);

    // Mod A & Mod B
    btnModAOn_.bindToggle(apvts_, params::modAOn);
    btnModA1Shot_.bindToggle(apvts_, params::modAOneShot);
    btnModASync_.bindToggle(apvts_, params::modASync);
    btnModBOn_.bindToggle(apvts_, params::modBOn);
    btnModB1Shot_.bindToggle(apvts_, params::modBOneShot);
    btnModBSync_.bindToggle(apvts_, params::modBSync);
    for (juce::Component* c : { static_cast<juce::Component*>(&btnModAOn_), static_cast<juce::Component*>(&dispModA_),
                                static_cast<juce::Component*>(&btnModA1Shot_), static_cast<juce::Component*>(&btnModASync_),
                                static_cast<juce::Component*>(&selModATarget_), static_cast<juce::Component*>(&btnModBOn_),
                                static_cast<juce::Component*>(&dispModB_), static_cast<juce::Component*>(&btnModB1Shot_),
                                static_cast<juce::Component*>(&btnModBSync_), static_cast<juce::Component*>(&selModBTarget_) })
        addAndMakeVisible(*c);

    kModARate_  = makeKnob(params::modARate, "rate", "Mod A Rate", false, ui::KnobColor::Yellow, 29.0f);
    kModAPitch_ = makeKnob(params::modAPitch, "pitch", "Mod A -> Pitch", true, ui::KnobColor::Teal, 24.0f);
    kModAIndex_ = makeKnob(params::modAIndex, "index", "Mod A -> Index", true, ui::KnobColor::Teal, 24.0f);
    kModAShift_ = makeKnob(params::modAShift, "shift", "Mod A -> Shift", true, ui::KnobColor::Teal, 24.0f);

    kModARate_->getSlider().textFromValueFunction = [this](double v)
    {
        if (apvts_.getRawParameterValue(params::modASync)->load() >= 0.5f)
            return juce::String(dsp::Modulator::getSyncDivisionName(dsp::Modulator::rateNormToSyncIndex(static_cast<float>(v))));
        return juce::String(dsp::Modulator::rateNormToHz(static_cast<float>(v)), 2) + " Hz";
    };

    kModBRate_   = makeKnob(params::modBRate, "rate", "Mod B Rate", false, ui::KnobColor::Yellow, 29.0f);
    kModBMotion_ = makeKnob(params::modBMotion, "motion", "Mod B -> Motion", true, ui::KnobColor::Teal, 24.0f);
    kModBVol_    = makeKnob(params::modBVol, "vol", "Mod B -> Volume", true, ui::KnobColor::Teal, 24.0f);
    kModBFilter_ = makeKnob(params::modBFilter, "filter", "Mod B -> Filter", true, ui::KnobColor::Teal, 24.0f);
    kModBModA_   = makeKnob(params::modBModA, "mod:A", "Mod B -> Mod A", true, ui::KnobColor::Teal, 24.0f);

    kModBRate_->getSlider().textFromValueFunction = [this](double v)
    {
        if (apvts_.getRawParameterValue(params::modBSync)->load() >= 0.5f)
            return juce::String(dsp::Modulator::getSyncDivisionName(dsp::Modulator::rateNormToSyncIndex(static_cast<float>(v))));
        return juce::String(dsp::Modulator::rateNormToHz(static_cast<float>(v)), 2) + " Hz";
    };

    // Filter Env
    addAndMakeVisible(envFilterEnv_);
    btnFEnvInv_.bindToggle(apvts_, params::fenvInvert);
    addAndMakeVisible(btnFEnvInv_);
    kFEnvAmt_ = makeKnob(params::fenvAmount, "amt", "Filter Envelope Depth", false, ui::KnobColor::Teal, 25.0f);

    // Osc A & Osc B
    btnOscAOn_.bindToggle(apvts_, params::oscAOn);
    btnOscBOn_.bindToggle(apvts_, params::oscBOn);
    slIndexA_.bindToParam(apvts_, params::oscAIndex);
    slIndexB_.bindToParam(apvts_, params::oscBIndex);
    slVolA_.bindToParam(apvts_, params::oscAVol);
    slVolB_.bindToParam(apvts_, params::oscBVol);
    for (juce::Component* c : { static_cast<juce::Component*>(&btnOscAOn_), static_cast<juce::Component*>(&dispOscA_),
                                static_cast<juce::Component*>(&slIndexA_), static_cast<juce::Component*>(&envOscA_),
                                static_cast<juce::Component*>(&slVolA_), static_cast<juce::Component*>(&btnOscBOn_),
                                static_cast<juce::Component*>(&dispOscB_), static_cast<juce::Component*>(&slIndexB_),
                                static_cast<juce::Component*>(&envOscB_), static_cast<juce::Component*>(&slVolB_) })
        addAndMakeVisible(*c);

    kMotionA_ = makeKnob(params::oscAMotion, "motion", "Osc A Motion", false, ui::KnobColor::Yellow, 29.0f);
    kShiftA_  = makeKnob(params::oscAShift,  "shift",  "Osc A Shift",  true,  ui::KnobColor::Teal,   26.0f);
    kOctA_    = makeKnob(params::oscAOct,    "octave", "Osc A Octave", true,  ui::KnobColor::Cream,  25.0f);
    kSemiA_   = makeKnob(params::oscASemi,   "semi",   "Osc A Semi",   false, ui::KnobColor::Cream,  25.0f);
    kCentA_   = makeKnob(params::oscACent,   "cent",   "Osc A Cent",   true,  ui::KnobColor::Cream,  25.0f);

    kMotionB_ = makeKnob(params::oscBMotion, "motion", "Osc B Motion", false, ui::KnobColor::Yellow, 29.0f);
    kShiftB_  = makeKnob(params::oscBShift,  "shift",  "Osc B Shift",  true,  ui::KnobColor::Teal,   26.0f);
    kOctB_    = makeKnob(params::oscBOct,    "octave", "Osc B Octave", true,  ui::KnobColor::Cream,  25.0f);
    kSemiB_   = makeKnob(params::oscBSemi,   "semi",   "Osc B Semi",   false, ui::KnobColor::Cream,  25.0f);
    kCentB_   = makeKnob(params::oscBCent,   "cent",   "Osc B Cent",   true,  ui::KnobColor::Cream,  25.0f);

    // Routing & Shaper & Filters
    btnRouteAToA_.bindToggle(apvts_, params::routeOscAToA);
    btnRouteAToB_.bindToggle(apvts_, params::routeOscAToB);
    btnRouteBToB_.bindToggle(apvts_, params::routeOscBToB);
    btnRouteFBToA_.bindToggle(apvts_, params::routeFilterBToA);
    for (auto* b : { &btnRouteAToA_, &btnRouteAToB_, &btnRouteBToB_, &btnRouteFBToA_ })
    {
        b->setOnStateChange([this]() { repaint(); });
        addAndMakeVisible(*b);
    }

    btnShaperOn_.bindToggle(apvts_, params::shaperOn);
    addAndMakeVisible(btnShaperOn_);
    addAndMakeVisible(selShaperMode_);
    kShaperAmt_ = makeKnob(params::shaperAmt, "amt", "Waveshaper Amount", false, ui::KnobColor::Teal, 25.0f);

    btnFltAOn_.bindToggle(apvts_, params::fltAOn);
    btnFltAEnv_.bindToggle(apvts_, params::fltAEnv);
    btnFltAKbd_.bindToggle(apvts_, params::fltAKbd);
    addAndMakeVisible(btnFltAOn_);
    addAndMakeVisible(btnFltAEnv_);
    addAndMakeVisible(btnFltAKbd_);
    addAndMakeVisible(selFltAMode_);
    kFltARes_  = makeKnob(params::fltARes,  "res",  "Filter A Resonance", false, ui::KnobColor::Yellow, 27.0f);
    kFltAFreq_ = makeKnob(params::fltAFreq, "freq", "Filter A Frequency", false, ui::KnobColor::Cream,  40.0f);

    btnFltBOn_.bindToggle(apvts_, params::fltBOn);
    btnFltBEnv_.bindToggle(apvts_, params::fltBEnv);
    btnFltBKbd_.bindToggle(apvts_, params::fltBKbd);
    addAndMakeVisible(btnFltBOn_);
    addAndMakeVisible(btnFltBEnv_);
    addAndMakeVisible(btnFltBKbd_);
    addAndMakeVisible(selFltBMode_);
    kFltBRes_  = makeKnob(params::fltBRes,  "res",  "Filter B Resonance", false, ui::KnobColor::Yellow, 27.0f);
    kFltBFreq_ = makeKnob(params::fltBFreq, "freq", "Filter B Frequency", false, ui::KnobColor::Cream,  42.0f);

    // Output
    addAndMakeVisible(ledMeter_);
    kMasterSpread_ = makeKnob(params::masterSpread, "spread", "Stereo Spread", false, ui::KnobColor::Dark,   28.0f);
    kMasterVol_    = makeKnob(params::masterVol,    "volume", "Master Volume", false, ui::KnobColor::Yellow, 34.0f);

    // Collapsible keyboard drawer (hidden by default; keeps 1400x520 pure Malström!)
    for (auto* btn : { &octDownBtn_, &octUpBtn_ })
    {
        btn->setWantsKeyboardFocus(false);
        addChildComponent(btn);
    }
    octDownBtn_.onClick = [this]() { shiftQwertyOctave(-1); };
    octUpBtn_.onClick = [this]() { shiftQwertyOctave(+1); };

    keyboardComp_.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, ui::Palette::knobCream);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::blackNoteColourId, ui::Palette::rackChassis);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, ui::Palette::borderDark);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, ui::Palette::lcdGreen.withAlpha(0.40f));
    keyboardComp_.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, ui::Palette::amberBright);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::textLabelColourId, ui::Palette::labelDark);
    keyboardComp_.setAvailableRange(24, 115);
    keyboardComp_.setKeyWidth(21.6f);
    keyboardComp_.setLowestVisibleKey(48);
    keyboardComp_.setKeyPressBaseOctave(qwertyOctave_);
    addChildComponent(keyboardComp_);

    setSize(kBaseWidth, kBaseHeight);
}

bool GraintableSynthEditor::ContentRoot::getParamBool(const char* id) const
{
    if (const auto* raw = apvts_.getRawParameterValue(id))
        return raw->load() >= 0.5f;
    return false;
}

void GraintableSynthEditor::ContentRoot::stepPreset(int delta)
{
    auto& pm = processor_.getPresetManager();
    const int cnt = pm.getNumPresets();
    if (cnt > 0)
    {
        pm.loadPreset((pm.getCurrentPresetIndex() + delta + cnt) % cnt);
        dispPreset_.refreshPreset();
    }
}

void GraintableSynthEditor::ContentRoot::savePresetDialog()
{
    auto userDir = processor_.getPresetManager().getUserPresetsDirectory();
    userDir.createDirectory();
    fileChooser_ = std::make_unique<juce::FileChooser>("Save Graintable Preset", userDir.getChildFile("MyPreset.gtpreset"), "*.gtpreset");
    fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis = juce::Component::SafePointer<ContentRoot>(this)](const juce::FileChooser& fc)
    {
        if (safeThis == nullptr) return;
        const auto f = fc.getResult();
        if (f != juce::File())
        {
            const auto target = f.hasFileExtension(".gtpreset") ? f : f.withFileExtension(".gtpreset");
            safeThis->processor_.getPresetManager().savePresetToFile(target, target.getFileNameWithoutExtension(), "User");
            safeThis->dispPreset_.refreshPreset();
        }
    });
}

void GraintableSynthEditor::ContentRoot::loadPresetDialog()
{
    auto userDir = processor_.getPresetManager().getUserPresetsDirectory();
    fileChooser_ = std::make_unique<juce::FileChooser>("Load Graintable Preset",
        userDir.isDirectory() ? userDir : juce::File::getSpecialLocation(juce::File::userHomeDirectory), "*.gtpreset");
    fileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis = juce::Component::SafePointer<ContentRoot>(this)](const juce::FileChooser& fc)
    {
        if (safeThis == nullptr) return;
        const auto f = fc.getResult();
        if (f.existsAsFile())
        {
            safeThis->processor_.getPresetManager().loadPresetFromFile(f);
            safeThis->dispPreset_.refreshPreset();
        }
    });
}

void GraintableSynthEditor::ContentRoot::setKeyboardVisible(bool visible)
{
    keyboardVisible_ = visible;
    keyboardComp_.setVisible(visible);
    octDownBtn_.setVisible(visible);
    octUpBtn_.setVisible(visible);
    bgDirty_ = true;
    resized();
    repaint();
}

void GraintableSynthEditor::ContentRoot::shiftQwertyOctave(int delta)
{
    qwertyOctave_ = std::clamp(qwertyOctave_ + delta, 1, 7);
    keyboardComp_.setKeyPressBaseOctave(qwertyOctave_);
    keyboardComp_.setLowestVisibleKey(std::clamp((qwertyOctave_ - 1) * 12, 24, 84));
    repaint();
}

void GraintableSynthEditor::ContentRoot::timerUpdate(const TelemetrySnapshot& snap)
{
    wheelPB_.setExternalWheelValue(snap.pitchBendNorm);
    wheelMod_.setExternalWheelValue(snap.modWheelNorm);
    ledMeter_.setStereoLevels(snap.peakLeft, snap.peakRight);

    if (snap.midiNoteOnCount != lastMidiSeen_)
    {
        lastMidiSeen_ = snap.midiNoteOnCount;
        noteOnGlow_ = 1.0f;
        ledNoteOn_.setGlow(noteOnGlow_);
    }
    else if (noteOnGlow_ > 0.0f)
    {
        noteOnGlow_ = std::max(0.0f, noteOnGlow_ - 0.14f);
        ledNoteOn_.setGlow(noteOnGlow_);
    }

    if (snap.activeVoices > 0)
    {
        dispOscA_.setLiveGrainPosition(snap.oscAGrainPos);
        dispOscB_.setLiveGrainPosition(snap.oscBGrainPos);
    }
    else
    {
        dispOscA_.setLiveGrainPosition(-1.0f);
        dispOscB_.setLiveGrainPosition(-1.0f);
    }
}

void GraintableSynthEditor::ContentRoot::resized()
{
    using namespace ui;
    bgDirty_ = true;

    const int W = kBaseWidth;
    const int H = kBaseHeight;

    // Header
    dispPreset_.setBounds(spec::dispPreset.toPixels(W, H));
    const auto stepRect = spec::btnPresetStep.toPixels(W, H);
    btnPresetUp_.setBounds(stepRect.getX(), stepRect.getY(), stepRect.getWidth(), stepRect.getHeight() / 2);
    btnPresetDown_.setBounds(stepRect.getX(), stepRect.getY() + stepRect.getHeight() / 2, stepRect.getWidth(), stepRect.getHeight() - stepRect.getHeight() / 2);
    btnPresetLoad_.setBounds(spec::btnPresetLoad.toPixels(W, H));
    btnPresetSave_.setBounds(spec::btnPresetSave.toPixels(W, H));

    // Discreet keyboard drawer toggle on bottom right rack ear (keeps 1400x520 faceplate untouched)
    btnKeysToggle_.setBounds(1344, 464, 46, 26);

    // Play / Velocity / Mod Wheel
    dispPoly_->setBounds(spec::dispPoly.toPixels(W, H));
    kPorta_->setBounds(spec::knobPorta.toPixels(W, H));
    dispPBRange_->setBounds(spec::dispPBRange.toPixels(W, H));
    wheelPB_.setBounds(spec::wheelPB.toPixels(W, H));
    wheelMod_.setBounds(spec::wheelMod.toPixels(W, H));
    btnLegato_.setBounds(spec::btnLegato.toPixels(W, H));
    ledNoteOn_.setBounds(spec::ledNoteOn.toPixels(W, H));

    kVelLvlA_->setBounds(spec::knobVelLvlA.toPixels(W, H));
    kVelLvlB_->setBounds(spec::knobVelLvlB.toPixels(W, H));
    kVelFEnv_->setBounds(spec::knobVelFEnv.toPixels(W, H));
    kVelAtk_->setBounds(spec::knobVelAtk.toPixels(W, H));
    kVelShift_->setBounds(spec::knobVelShift.toPixels(W, H));
    kVelMod_->setBounds(spec::knobVelMod.toPixels(W, H));
    selVelTarget_.setBounds(spec::selVelTarget.toPixels(W, H));

    kMWIndex_->setBounds(spec::knobMWIndex.toPixels(W, H));
    kMWShift_->setBounds(spec::knobMWShift.toPixels(W, H));
    kMWFilter_->setBounds(spec::knobMWFilter.toPixels(W, H));
    kMWMod_->setBounds(spec::knobMWMod.toPixels(W, H));
    selMWTarget_.setBounds(spec::selMWTarget.toPixels(W, H));

    // Mod A & Mod B
    btnModAOn_.setBounds(spec::btnModAOn.toPixels(W, H));
    dispModA_.setBounds(spec::dispModACurve.toPixels(W, H));
    btnModA1Shot_.setBounds(spec::btnModA1Shot.toPixels(W, H));
    btnModASync_.setBounds(spec::btnModASync.toPixels(W, H));
    selModATarget_.setBounds(spec::selModATarget.toPixels(W, H));
    kModARate_->setBounds(spec::knobModARate.toPixels(W, H));
    kModAPitch_->setBounds(spec::knobModAPitch.toPixels(W, H));
    kModAIndex_->setBounds(spec::knobModAIndex.toPixels(W, H));
    kModAShift_->setBounds(spec::knobModAShift.toPixels(W, H));

    btnModBOn_.setBounds(spec::btnModBOn.toPixels(W, H));
    dispModB_.setBounds(spec::dispModBCurve.toPixels(W, H));
    btnModB1Shot_.setBounds(spec::btnModB1Shot.toPixels(W, H));
    btnModBSync_.setBounds(spec::btnModBSync.toPixels(W, H));
    selModBTarget_.setBounds(spec::selModBTarget.toPixels(W, H));
    kModBRate_->setBounds(spec::knobModBRate.toPixels(W, H));
    kModBMotion_->setBounds(spec::knobModBMotion.toPixels(W, H));
    kModBVol_->setBounds(spec::knobModBVol.toPixels(W, H));
    kModBFilter_->setBounds(spec::knobModBFilter.toPixels(W, H));
    kModBModA_->setBounds(spec::knobModBModA.toPixels(W, H));

    // Filter Env
    envFilterEnv_.setBounds(spec::envFilterEnv.toPixels(W, H));
    btnFEnvInv_.setBounds(spec::btnFEnvInv.toPixels(W, H));
    kFEnvAmt_->setBounds(spec::knobFEnvAmt.toPixels(W, H));

    // Osc A & Osc B (+174px vertical offset for Osc B)
    constexpr float oscBOffset = 174.0f;
    btnOscAOn_.setBounds(spec::btnOscAOn.toPixels(W, H));
    dispOscA_.setBounds(spec::dispOscATable.toPixels(W, H));
    kMotionA_->setBounds(spec::knobOscAMotion.toPixels(W, H));
    slIndexA_.setBounds(spec::slOscAIndex.toPixels(W, H));
    kShiftA_->setBounds(spec::knobOscAShift.toPixels(W, H));
    kOctA_->setBounds(spec::knobOscAOct.toPixels(W, H));
    kSemiA_->setBounds(spec::knobOscASemi.toPixels(W, H));
    kCentA_->setBounds(spec::knobOscACent.toPixels(W, H));
    envOscA_.setBounds(spec::envOscAADSR.toPixels(W, H));
    slVolA_.setBounds(spec::slOscAVol.toPixels(W, H));

    btnOscBOn_.setBounds(shiftY(spec::btnOscAOn, oscBOffset).toPixels(W, H));
    dispOscB_.setBounds(shiftY(spec::dispOscATable, oscBOffset).toPixels(W, H));
    kMotionB_->setBounds(shiftY(spec::knobOscAMotion, oscBOffset).toPixels(W, H));
    slIndexB_.setBounds(shiftY(spec::slOscAIndex, oscBOffset).toPixels(W, H));
    kShiftB_->setBounds(shiftY(spec::knobOscAShift, oscBOffset).toPixels(W, H));
    kOctB_->setBounds(shiftY(spec::knobOscAOct, oscBOffset).toPixels(W, H));
    kSemiB_->setBounds(shiftY(spec::knobOscASemi, oscBOffset).toPixels(W, H));
    kCentB_->setBounds(shiftY(spec::knobOscACent, oscBOffset).toPixels(W, H));
    envOscB_.setBounds(shiftY(spec::envOscAADSR, oscBOffset).toPixels(W, H));
    slVolB_.setBounds(shiftY(spec::slOscAVol, oscBOffset).toPixels(W, H));

    // Routing & Shaper & Filters & Output
    btnRouteAToA_.setBounds(spec::btnRouteAToA.toPixels(W, H));
    btnRouteAToB_.setBounds(spec::btnRouteAToB.toPixels(W, H));
    btnRouteBToB_.setBounds(spec::btnRouteBToB.toPixels(W, H));
    btnRouteFBToA_.setBounds(spec::btnRouteFBToA.toPixels(W, H));

    btnShaperOn_.setBounds(spec::btnShaperOn.toPixels(W, H));
    selShaperMode_.setBounds(spec::selShaperMode.toPixels(W, H));
    kShaperAmt_->setBounds(spec::knobShaperAmt.toPixels(W, H));

    btnFltAOn_.setBounds(spec::btnFltAOn.toPixels(W, H));
    selFltAMode_.setBounds(spec::selFltAMode.toPixels(W, H));
    btnFltAEnv_.setBounds(spec::btnFltAEnv.toPixels(W, H));
    btnFltAKbd_.setBounds(spec::btnFltAKbd.toPixels(W, H));
    kFltARes_->setBounds(spec::knobFltARes.toPixels(W, H));
    kFltAFreq_->setBounds(spec::knobFltAFreq.toPixels(W, H));

    btnFltBOn_.setBounds(spec::btnFltBOn.toPixels(W, H));
    selFltBMode_.setBounds(spec::selFltBMode.toPixels(W, H));
    btnFltBEnv_.setBounds(spec::btnFltBEnv.toPixels(W, H));
    btnFltBKbd_.setBounds(spec::btnFltBKbd.toPixels(W, H));
    kFltBRes_->setBounds(spec::knobFltBRes.toPixels(W, H));
    kFltBFreq_->setBounds(spec::knobFltBFreq.toPixels(W, H));

    ledMeter_.setBounds(spec::ledOutputMeter.toPixels(W, H));
    kMasterSpread_->setBounds(spec::knobMasterSpread.toPixels(W, H));
    kMasterVol_->setBounds(spec::knobMasterVol.toPixels(W, H));

    // Optional collapsible keyboard drawer below 520px rack height
    if (keyboardVisible_)
    {
        rectKeys_ = juce::Rectangle<int>(16, kBaseHeight + 2, kBaseWidth - 32, kExpandedHeight - kBaseHeight - 6);
        auto ks = rectKeys_;
        auto octPanel = ks.removeFromLeft(132).reduced(4, 3);
        auto octBtns = octPanel.removeFromBottom(21);
        octDownBtn_.setBounds(octBtns.removeFromLeft(octBtns.getWidth() / 2).reduced(1));
        octUpBtn_.setBounds(octBtns.reduced(1));
        keyboardComp_.setBounds(ks.reduced(2, 2));
    }
    else
    {
        rectKeys_ = {};
        keyboardComp_.setBounds(0, kExpandedHeight + 10, kBaseWidth, 40);
    }
}

void GraintableSynthEditor::ContentRoot::rebuildBackgroundCache()
{
    using namespace ui;
    const int W = kBaseWidth;
    const int H = kBaseHeight;
    const int fullW = std::max(1, getWidth());
    const int fullH = std::max(1, getHeight());

    bgCache_ = juce::Image(juce::Image::ARGB, fullW, fullH, true);
    juce::Graphics g(bgCache_);

    CustomPanel::drawTexturedRackBackground(g, fullW, fullH, static_cast<float>(H));

    // Moss Header plaque + Gothic Malström logo
    const auto headerRect = spec::panelHeader.toPixels(W, H);
    fillTexturedPlate(g, headerRect.toFloat(), Palette::headerGreenTop, Palette::headerGreenBot, 0.045f, 0x9123a4u);
    drawGothicMalstromLogo(g, spec::logoZone.toFloatPixels(static_cast<float>(W), static_cast<float>(H)));
    g.setColour(Palette::labelLight.withAlpha(0.92f));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("G R A I N T A B L E   S Y N T H E S I Z E R",
               headerRect.getX() + 34, headerRect.getY() + 78, headerRect.getWidth() - 40, 15, juce::Justification::centred);

    // Darker matte slate-olive surface for Output section matching reference
    const auto outputRect = spec::panelOutput.toPixels(W, H);
    fillTexturedPlate(g, outputRect.toFloat(), Palette::outputPlateTop, Palette::outputPlateBot, 0.04f, 0x4512u);

    // Module frames & 20px vertical title strips
    CustomPanel::drawModuleSection(g, spec::panelPlay.toPixels(W, H), "", false);
    CustomPanel::drawModuleSection(g, spec::panelModA.toPixels(W, H), "MOD A", true);
    CustomPanel::drawModuleSection(g, spec::panelModB.toPixels(W, H), "MOD B", true);
    CustomPanel::drawModuleSection(g, spec::panelFilterEnv.toPixels(W, H), "FILTER ENV", false);
    CustomPanel::drawModuleSection(g, spec::panelOscA.toPixels(W, H), "OSC A", true);
    CustomPanel::drawModuleSection(g, spec::panelOscB.toPixels(W, H), "OSC B", true);
    CustomPanel::drawModuleSection(g, spec::panelShaper.toPixels(W, H), "SHAPER", true);
    CustomPanel::drawModuleSection(g, spec::panelFilterA.toPixels(W, H), "FILTER A", true);
    CustomPanel::drawModuleSection(g, outputRect, "", false);

    // Filter B with authentic 45-deg top-right chamfer (1164,336 -> 1188,362)
    {
        const auto fb = spec::panelFilterB.toPixels(W, H);
        CustomPanel::drawModuleSection(g, fb, "FILTER B", true);
        juce::Path chamfer;
        chamfer.startNewSubPath(1164.0f, 335.0f);
        chamfer.lineTo(1189.0f, 335.0f);
        chamfer.lineTo(1189.0f, 362.0f);
        chamfer.closeSubPath();
        g.setColour(Palette::outputPlateTop);
        g.fillPath(chamfer);
        g.setColour(Palette::borderDark);
        g.drawLine(1164.0f, 336.0f, 1188.0f, 362.0f, 1.3f);
    }

    // Play dividers & Velocity/MW capsule pockets (measured x=190, velTopY=194, mwTopY=346)
    CustomPanel::drawPlaySubDividers(
        g,
        spec::panelPlay.toPixels(W, H),
        190,
        194,
        346,
        spec::velPocketTop.toPixels(W, H),
        spec::mwPocketTop.toPixels(W, H));

    // Slanted Shaper -> Filter A pipe
    CustomPanel::drawSlantedShaperPipe(g, spec::panelShaperPipe.toPixels(W, H));

    // Diagonal figure-8 dark green pods behind Res & Freq in Filter A & Filter B
    CustomPanel::drawFilterDiagonalPod(g, kFltARes_->getBounds(), kFltARes_->getDialRadius(),
                                          kFltAFreq_->getBounds(), kFltAFreq_->getDialRadius());
    CustomPanel::drawFilterDiagonalPod(g, kFltBRes_->getBounds(), kFltBRes_->getDialRadius(),
                                          kFltBFreq_->getBounds(), kFltBFreq_->getDialRadius());

    if (keyboardVisible_ && !rectKeys_.isEmpty())
    {
        g.setColour(Palette::panelDark);
        g.fillRoundedRectangle(rectKeys_.toFloat(), 3.0f);
        g.setColour(Palette::borderDark);
        g.drawRoundedRectangle(rectKeys_.toFloat(), 3.0f, 1.0f);
    }

    bgDirty_ = false;
}

void GraintableSynthEditor::ContentRoot::paint(juce::Graphics& g)
{
    if (bgDirty_ || bgCache_.isNull() || bgCache_.getWidth() != getWidth() || bgCache_.getHeight() != getHeight())
        rebuildBackgroundCache();

    g.drawImageAt(bgCache_, 0, 0);

    // Dynamic routing pipe lines
    const auto routeRect = ui::spec::panelRouting.toPixels(kBaseWidth, kBaseHeight);
    ui::CustomPanel::drawRoutingSpineLines(
        g,
        btnRouteAToA_.getBounds().getCentre(),
        btnRouteAToB_.getBounds().getCentre(),
        btnRouteBToB_.getBounds().getCentre(),
        routeRect.getX(),
        routeRect.getRight(),
        getParamBool(params::routeOscAToA),
        getParamBool(params::routeOscAToB),
        getParamBool(params::routeOscBToB));

    ui::CustomPanel::drawFilterBridgeUpArrow(
        g,
        btnRouteFBToA_.getBounds().getCentre(),
        322, 344,
        924, 1092,
        getParamBool(params::routeFilterBToA));

    if (keyboardVisible_ && !rectKeys_.isEmpty())
    {
        const auto octLcd = juce::Rectangle<int>(rectKeys_.getX() + 6, rectKeys_.getY() + 4, 120, 22);
        g.setColour(ui::Palette::lcdBg);
        g.fillRoundedRectangle(octLcd.toFloat(), 2.0f);
        g.setColour(ui::Palette::lcdGreen);
        g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
        g.drawText("KEYS: A-K | OCT C" + juce::String(qwertyOctave_), octLcd.reduced(3, 0), juce::Justification::centred);
    }
}

// ==============================================================================
// GraintableSynthEditor
// ==============================================================================
GraintableSynthEditor::GraintableSynthEditor(GraintableSynthProcessor& proc)
    : AudioProcessorEditor(&proc),
      processor_(proc),
      contentRoot_(proc, [this](bool visible) { setKeyboardVisible(visible); })
{
    setLookAndFeel(&lookAndFeel_);
    addAndMakeVisible(contentRoot_);
    setWantsKeyboardFocus(true);

    constrainer_.setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    constrainer_.setSizeLimits(700, 260, 2100, 780);
    setConstrainer(&constrainer_);
    setResizable(true, true);
    setSize(kBaseWidth, kBaseHeight);

    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<GraintableSynthEditor>(this)]()
    {
        if (safeThis != nullptr && safeThis->isShowing())
            safeThis->grabKeyboardFocus();
    });

    startTimerHz(30);
}

GraintableSynthEditor::~GraintableSynthEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void GraintableSynthEditor::setKeyboardVisible(bool visible)
{
    if (keyboardVisible_ == visible)
        return;

    keyboardVisible_ = visible;
    contentRoot_.setKeyboardVisible(visible);

    const int logicalH = visible ? kExpandedHeight : kBaseHeight;
    constrainer_.setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(logicalH));
    constrainer_.setSizeLimits(700, visible ? 294 : 260, 2100, visible ? 882 : 780);

    const int curW = std::max(700, getWidth());
    const int newH = static_cast<int>(std::lround(static_cast<double>(curW) * static_cast<double>(logicalH) / static_cast<double>(kBaseWidth)));
    setSize(curW, newH);
}

bool GraintableSynthEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.isKeyCode(juce::KeyPress::F1Key))
    {
        setKeyboardVisible(!keyboardVisible_);
        return true;
    }

    const auto ch = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());
    if (ch == 'z')
    {
        contentRoot_.shiftQwertyOctave(-1);
        return true;
    }
    if (ch == 'x')
    {
        contentRoot_.shiftQwertyOctave(+1);
        return true;
    }
    return contentRoot_.keyboardComp_.keyPressed(key);
}

bool GraintableSynthEditor::keyStateChanged(bool isKeyDown)
{
    return contentRoot_.keyboardComp_.keyStateChanged(isKeyDown);
}

void GraintableSynthEditor::timerCallback()
{
    contentRoot_.timerUpdate(processor_.getTelemetry());
}

void GraintableSynthEditor::paint(juce::Graphics& g)
{
    g.fillAll(ui::Palette::rackChassis);
}

void GraintableSynthEditor::resized()
{
    const int logicalH = keyboardVisible_ ? kExpandedHeight : kBaseHeight;
    const float scaleX = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    const float scaleY = static_cast<float>(getHeight()) / static_cast<float>(logicalH);
    const float scale = std::min(scaleX, scaleY);

    contentRoot_.setSize(kBaseWidth, logicalH);
    contentRoot_.setTransform(juce::AffineTransform::scale(scale));
    contentRoot_.setTopLeftPosition(0, 0);
}

} // namespace graintable
