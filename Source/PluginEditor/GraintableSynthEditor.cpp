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
} // namespace

// ==============================================================================
// ContentRoot
// ==============================================================================
GraintableSynthEditor::ContentRoot::ContentRoot(GraintableSynthProcessor& proc,
                                                std::function<void(bool)> onToggleKeyboard)
    : processor_(proc),
      apvts_(proc.getAPVTS()),
      presetBar_(proc, std::move(onToggleKeyboard)),
      pitchWheel_(true, [&proc](float v) { proc.setPitchBendFromUI(v); }),
      modWheel_(false, [&proc](float v) { proc.setModWheelFromUI(v); }),
      swVelTarget_(apvts_, params::velTarget, "Velocity target for Atk, Shift and Mod (A, Both, or B)"),
      swMWTarget_(apvts_, params::mwTarget, "Mod Wheel target (A, Both, or B)"),
      dispOscA_(apvts_, proc.getVoiceManager().getLibrary(), params::oscATable, params::oscAIndex),
      dispOscB_(apvts_, proc.getVoiceManager().getLibrary(), params::oscBTable, params::oscBIndex),
      dispModA_(apvts_, params::modACurve),
      dispModB_(apvts_, params::modBCurve),
      swModATarget_(apvts_, params::modATarget, "Mod A destination target (A, Both, or B)"),
      swModBTarget_(apvts_, params::modBTarget, "Mod B destination target (A, Both, or B)"),
      shaperModeLED_(apvts_, params::shaperMode, getShaperModeNames(), "Shaper Waveshaping Mode"),
      routingPanel_(apvts_),
      filterBridge_(apvts_),
      fltAModeLED_(apvts_, params::fltAMode, getFilterModeNames(), "Filter A Mode"),
      fltBModeLED_(apvts_, params::fltBMode, getFilterModeNames(), "Filter B Mode"),
      keyboardComp_(proc.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    addAndMakeVisible(presetBar_);

    auto makeKnob = [this](const char* id, const juce::String& lbl, const juce::String& tip,
                           bool bipolar = false, int colorTag = 0)
    {
        auto k = std::make_unique<ui::LabeledKnob>(apvts_, id, lbl, tip, bipolar, colorTag);
        addAndMakeVisible(*k);
        return k;
    };

    auto makeVSlider = [this](const char* id, const juce::String& lbl, const juce::String& tip, bool inGreenWell = false)
    {
        auto s = std::make_unique<ui::LabeledVerticalSlider>(apvts_, id, lbl, tip, inGreenWell);
        addAndMakeVisible(*s);
        return s;
    };

    // Play & MIDI Left Column
    spinPoly_ = std::make_unique<ui::NumericSpinnerDisplay>(
        apvts_, params::playPolyphony, "polyphony", 1, 16, "Maximum Polyphony (1-16 voices)");
    addAndMakeVisible(*spinPoly_);
    kPorta_ = makeKnob(params::playPorta, "portamento", "Portamento pitch glide time", false, 0);
    spinPBRange_ = std::make_unique<ui::NumericSpinnerDisplay>(
        apvts_, params::playPBRange, "range", 0, 24, "Pitch Bend Range in semitones (0-24)");
    addAndMakeVisible(*spinPBRange_);

    btnLegato_.getProperties().set("hardwareSide", true);
    btnLegato_.setTooltip("Legato: monophonic glide on overlapping notes, polyphonic on separated notes");
    addAndMakeVisible(btnLegato_);
    attLegato_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::playLegato, btnLegato_);

    addAndMakeVisible(pitchWheel_);
    addAndMakeVisible(modWheel_);

    kVelLvlA_  = makeKnob(params::velLvlA, "lvl:A", "Velocity to Osc A Level", true, 0);
    kVelLvlB_  = makeKnob(params::velLvlB, "lvl:B", "Velocity to Osc B Level", true, 0);
    kVelFEnv_  = makeKnob(params::velFEnv, "f.env", "Velocity to Filter Envelope Amount", true, 0);
    kVelAtk_   = makeKnob(params::velAtk, "atk", "Velocity to Amp Envelope Attack", true, 0);
    kVelShift_ = makeKnob(params::velShift, "shift", "Velocity to Graintable Shift", true, 0);
    kVelMod_   = makeKnob(params::velMod, "mod", "Velocity to Modulator Amounts", true, 0);
    addAndMakeVisible(swVelTarget_);

    kMWIndex_  = makeKnob(params::mwIndex, "index", "Mod Wheel to Graintable Index", true, 0);
    kMWShift_  = makeKnob(params::mwShift, "shift", "Mod Wheel to Graintable Shift", true, 0);
    kMWFilter_ = makeKnob(params::mwFilter, "filter", "Mod Wheel to Filter Cutoff Frequency", true, 0);
    kMWMod_    = makeKnob(params::mwMod, "mod", "Mod Wheel to Modulator Amounts", true, 0);
    addAndMakeVisible(swMWTarget_);

    // Osc A
    btnOscAOn_.setTooltip("Enable/Disable Oscillator A");
    addAndMakeVisible(btnOscAOn_);
    attOscAOn_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::oscAOn, btnOscAOn_);
    addAndMakeVisible(dispOscA_);
    slIndexA_.setSliderStyle(juce::Slider::LinearHorizontal);
    slIndexA_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slIndexA_.setPopupDisplayEnabled(true, true, nullptr);
    slIndexA_.setWantsKeyboardFocus(false);
    slIndexA_.setTooltip("Osc A Index (0-127): initial grain position mapped across full Graintable");
    addAndMakeVisible(slIndexA_);
    attIndexA_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts_, params::oscAIndex, slIndexA_);

    kMotionA_ = makeKnob(params::oscAMotion, "motion", "Osc A Motion: table traversal speed (leftmost = static)", false, 1);
    kShiftA_  = makeKnob(params::oscAShift, "shift", "Osc A Shift: formant/harmonic timbre resampling", true, 3);
    kOctA_    = makeKnob(params::oscAOct, "octave", "Osc A Octave (-4 to +4)", true, 0);
    kSemiA_   = makeKnob(params::oscASemi, "semi", "Osc A Semitones (0 to +12)", false, 0);
    kCentA_   = makeKnob(params::oscACent, "cent", "Osc A Fine Tune (-50 to +50 cents)", true, 0);
    slAtkA_   = makeVSlider(params::oscAAttack, "A", "Osc A Amp Attack", true);
    slDecA_   = makeVSlider(params::oscADecay, "D", "Osc A Amp Decay", true);
    slSusA_   = makeVSlider(params::oscASustain, "S", "Osc A Amp Sustain", true);
    slRelA_   = makeVSlider(params::oscARelease, "R", "Osc A Amp Release", true);
    slVolA_   = makeVSlider(params::oscAVol, "vol", "Osc A Output Level", false);

    // Osc B
    btnOscBOn_.setTooltip("Enable/Disable Oscillator B");
    addAndMakeVisible(btnOscBOn_);
    attOscBOn_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::oscBOn, btnOscBOn_);
    addAndMakeVisible(dispOscB_);
    slIndexB_.setSliderStyle(juce::Slider::LinearHorizontal);
    slIndexB_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slIndexB_.setPopupDisplayEnabled(true, true, nullptr);
    slIndexB_.setWantsKeyboardFocus(false);
    slIndexB_.setTooltip("Osc B Index (0-127): initial grain position mapped across full Graintable");
    addAndMakeVisible(slIndexB_);
    attIndexB_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts_, params::oscBIndex, slIndexB_);

    kMotionB_ = makeKnob(params::oscBMotion, "motion", "Osc B Motion: table traversal speed (leftmost = static)", false, 1);
    kShiftB_  = makeKnob(params::oscBShift, "shift", "Osc B Shift: formant/harmonic timbre resampling", true, 3);
    kOctB_    = makeKnob(params::oscBOct, "octave", "Osc B Octave (-4 to +4)", true, 0);
    kSemiB_   = makeKnob(params::oscBSemi, "semi", "Osc B Semitones (0 to +12)", false, 0);
    kCentB_   = makeKnob(params::oscBCent, "cent", "Osc B Fine Tune (-50 to +50 cents)", true, 0);
    slAtkB_   = makeVSlider(params::oscBAttack, "A", "Osc B Amp Attack", true);
    slDecB_   = makeVSlider(params::oscBDecay, "D", "Osc B Amp Decay", true);
    slSusB_   = makeVSlider(params::oscBSustain, "S", "Osc B Amp Sustain", true);
    slRelB_   = makeVSlider(params::oscBRelease, "R", "Osc B Amp Release", true);
    slVolB_   = makeVSlider(params::oscBVol, "vol", "Osc B Output Level", false);

    // Mod A
    btnModAOn_.setTooltip("Enable/Disable Modulator A");
    btnModAOneShot_.setTooltip("One Shot: Mod A plays once per note like an envelope");
    btnModASync_.setTooltip("Synchronize Mod A to host DAW tempo (16 divisions)");
    for (auto* b : { &btnModAOn_, &btnModAOneShot_, &btnModASync_ })
        addAndMakeVisible(b);
    attModAOn_      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modAOn, btnModAOn_);
    attModASync_    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modASync, btnModASync_);
    attModAOneShot_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modAOneShot, btnModAOneShot_);
    addAndMakeVisible(dispModA_);
    addAndMakeVisible(swModATarget_);

    kModARate_  = makeKnob(params::modARate, "rate", "Mod A Rate (Hz free, or beat division when Sync is on)", false, 1);
    kModAPitch_ = makeKnob(params::modAPitch, "pitch", "Mod A -> Oscillator Pitch (bipolar)", true, 3);
    kModAIndex_ = makeKnob(params::modAIndex, "index", "Mod A -> Graintable Index (bipolar)", true, 3);
    kModAShift_ = makeKnob(params::modAShift, "shift", "Mod A -> Graintable Shift (bipolar)", true, 3);

    kModARate_->getSlider().textFromValueFunction = [this](double v)
    {
        if (apvts_.getRawParameterValue(params::modASync)->load() >= 0.5f)
            return juce::String(dsp::Modulator::getSyncDivisionName(dsp::Modulator::rateNormToSyncIndex(static_cast<float>(v))));
        return juce::String(dsp::Modulator::rateNormToHz(static_cast<float>(v)), 2) + " Hz";
    };

    // Mod B
    btnModBOn_.setTooltip("Enable/Disable Modulator B");
    btnModBOneShot_.setTooltip("One Shot: Mod B plays once per note like an envelope");
    btnModBSync_.setTooltip("Synchronize Mod B to host DAW tempo (16 divisions)");
    for (auto* b : { &btnModBOn_, &btnModBOneShot_, &btnModBSync_ })
        addAndMakeVisible(b);
    attModBOn_      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modBOn, btnModBOn_);
    attModBSync_    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modBSync, btnModBSync_);
    attModBOneShot_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modBOneShot, btnModBOneShot_);
    addAndMakeVisible(dispModB_);
    addAndMakeVisible(swModBTarget_);

    kModBRate_   = makeKnob(params::modBRate, "rate", "Mod B Rate (Hz free, or beat division when Sync is on)", false, 1);
    kModBMotion_ = makeKnob(params::modBMotion, "motion", "Mod B -> Graintable Motion Speed (bipolar)", true, 3);
    kModBVol_    = makeKnob(params::modBVol, "vol", "Mod B -> Oscillator Volume (bipolar)", true, 3);
    kModBFilter_ = makeKnob(params::modBFilter, "filter", "Mod B -> Filter Cutoff Frequency (bipolar)", true, 3);
    kModBModA_   = makeKnob(params::modBModA, "mod:A", "Mod B -> Mod A Total Amount (bipolar)", true, 3);

    kModBRate_->getSlider().textFromValueFunction = [this](double v)
    {
        if (apvts_.getRawParameterValue(params::modBSync)->load() >= 0.5f)
            return juce::String(dsp::Modulator::getSyncDivisionName(dsp::Modulator::rateNormToSyncIndex(static_cast<float>(v))));
        return juce::String(dsp::Modulator::rateNormToHz(static_cast<float>(v)), 2) + " Hz";
    };

    // Shaper & Routing
    btnShaperOn_.setTooltip("Enable/Disable Waveshaper (positioned before Filter A)");
    addAndMakeVisible(btnShaperOn_);
    attShaperOn_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::shaperOn, btnShaperOn_);
    addAndMakeVisible(shaperModeLED_);
    kShaperAmt_ = makeKnob(params::shaperAmt, "amt", "Waveshaper Intensity", false, 3);
    addAndMakeVisible(routingPanel_);
    addAndMakeVisible(filterBridge_);

    // Filter A & Filter B & Filter Env
    btnFltAOn_.setTooltip("Enable/Disable Filter A");
    btnFltAEnv_.setTooltip("Enable Filter Envelope modulation for Filter A");
    btnFltAKbd_.setTooltip("Filter A Keyboard Tracking");
    btnFltBOn_.setTooltip("Enable/Disable Filter B");
    btnFltBEnv_.setTooltip("Enable Filter Envelope modulation for Filter B");
    btnFltBKbd_.setTooltip("Filter B Keyboard Tracking");
    for (auto* b : { &btnFltAOn_, &btnFltAEnv_, &btnFltAKbd_, &btnFltBOn_, &btnFltBEnv_, &btnFltBKbd_ })
        addAndMakeVisible(b);

    attFltAOn_  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltAOn, btnFltAOn_);
    attFltAKbd_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltAKbd, btnFltAKbd_);
    attFltAEnv_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltAEnv, btnFltAEnv_);
    attFltBOn_  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltBOn, btnFltBOn_);
    attFltBKbd_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltBKbd, btnFltBKbd_);
    attFltBEnv_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltBEnv, btnFltBEnv_);

    addAndMakeVisible(fltAModeLED_);
    addAndMakeVisible(fltBModeLED_);
    kFltAFreq_ = makeKnob(params::fltAFreq, "freq", "Filter A Cutoff / AM Carrier Frequency (20 Hz - 20 kHz)", false, 0);
    kFltARes_  = makeKnob(params::fltARes, "res", "Filter A Resonance / Comb Feedback / AM Mix", false, 1);
    kFltBFreq_ = makeKnob(params::fltBFreq, "freq", "Filter B Cutoff / AM Carrier Frequency (20 Hz - 20 kHz)", false, 0);
    kFltBRes_  = makeKnob(params::fltBRes, "res", "Filter B Resonance / Comb Feedback / AM Mix", false, 1);

    slFEnvAtk_ = makeVSlider(params::fenvAttack, "A", "Filter Envelope Attack", true);
    slFEnvDec_ = makeVSlider(params::fenvDecay, "D", "Filter Envelope Decay", true);
    slFEnvSus_ = makeVSlider(params::fenvSustain, "S", "Filter Envelope Sustain", true);
    slFEnvRel_ = makeVSlider(params::fenvRelease, "R", "Filter Envelope Release", true);
    btnFEnvInv_.setTooltip("Invert Filter Envelope polarity");
    addAndMakeVisible(btnFEnvInv_);
    attFEnvInv_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fenvInvert, btnFEnvInv_);
    kFEnvAmt_   = makeKnob(params::fenvAmount, "amt", "Filter Envelope Depth", false, 3);

    // Output (Spread = Dark Charcoal 4, Volume = Yellow 1 — exact Malström hardware!)
    kMasterSpread_ = makeKnob(params::masterSpread, "spread", "Stereo Spread between Channel A (L) and Channel B (R)", false, 4);
    kMasterVol_    = makeKnob(params::masterVol, "volume", "Master Output Volume", false, 1);

    // Collapsible Interactive On-Screen & QWERTY Keyboard
    for (auto* btn : { &octDownBtn_, &octUpBtn_ })
    {
        btn->setWantsKeyboardFocus(false);
        addChildComponent(btn);
    }
    octDownBtn_.setTooltip("Lower QWERTY keyboard octave (Z)");
    octUpBtn_.setTooltip("Raise QWERTY keyboard octave (X)");
    octDownBtn_.onClick = [this]() { shiftQwertyOctave(-1); };
    octUpBtn_.onClick = [this]() { shiftQwertyOctave(+1); };

    keyboardComp_.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, ui::Palette::knobCream);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::blackNoteColourId, ui::Palette::rackChassis);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, ui::Palette::borderDark);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, ui::Palette::lcdGreen.withAlpha(0.40f));
    keyboardComp_.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, ui::Palette::amberBright);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::textLabelColourId, ui::Palette::labelDark);
    keyboardComp_.setAvailableRange(24, 115);
    keyboardComp_.setKeyWidth(20.6f);
    keyboardComp_.setLowestVisibleKey(48);
    keyboardComp_.setKeyPressBaseOctave(qwertyOctave_);
    addChildComponent(keyboardComp_);

    for (auto* b : { &btnLegato_, &btnOscAOn_, &btnOscBOn_, &btnModAOn_, &btnModASync_, &btnModAOneShot_,
                     &btnModBOn_, &btnModBSync_, &btnModBOneShot_, &btnShaperOn_,
                     &btnFltAOn_, &btnFltAKbd_, &btnFltAEnv_, &btnFltBOn_, &btnFltBKbd_, &btnFltBEnv_, &btnFEnvInv_ })
    {
        b->setWantsKeyboardFocus(false);
    }

    for (auto* pwr : { &btnOscAOn_, &btnOscBOn_, &btnModAOn_, &btnModBOn_, &btnShaperOn_, &btnFltAOn_, &btnFltBOn_ })
        pwr->getProperties().set("powerSquare", true);

    for (auto* hsm : { &btnModAOneShot_, &btnModASync_, &btnModBOneShot_, &btnModBSync_,
                       &btnFltAEnv_, &btnFltAKbd_, &btnFltBEnv_, &btnFltBKbd_, &btnFEnvInv_ })
    {
        hsm->getProperties().set("hardwareSmall", true);
    }

    setSize(kBaseWidth, kBaseHeight);
}

void GraintableSynthEditor::ContentRoot::setKeyboardVisible(bool visible)
{
    keyboardVisible_ = visible;
    keyboardComp_.setVisible(visible);
    octDownBtn_.setVisible(visible);
    octUpBtn_.setVisible(visible);
    presetBar_.setKeyboardToggleState(visible);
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
    pitchWheel_.setExternalValue(snap.pitchBendNorm);
    modWheel_.setExternalValue(snap.modWheelNorm);

    const bool levelsChanged = std::abs(snap.peakLeft - peakLeft_) > 0.015f
                            || std::abs(snap.peakRight - peakRight_) > 0.015f;
    peakLeft_  = snap.peakLeft;
    peakRight_ = snap.peakRight;

    if (snap.midiNoteOnCount != lastMidiSeen_)
    {
        lastMidiSeen_ = snap.midiNoteOnCount;
        noteOnGlow_ = 1.0f;
        repaint();
    }
    else if (noteOnGlow_ > 0.0f)
    {
        noteOnGlow_ = std::max(0.0f, noteOnGlow_ - 0.14f);
        repaint();
    }
    else if (levelsChanged)
    {
        repaint(rectOut_);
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

void GraintableSynthEditor::ContentRoot::layoutPlayColumn(juce::Rectangle<int> bounds)
{
    rectPlay_ = bounds;
    auto area = bounds.reduced(5, 4);

    // Left sub-column: polyphony, portamento, range, 3D pitch & mod wheels
    auto leftCol = area.removeFromLeft(98);
    spinPoly_->setBounds(leftCol.removeFromTop(42).reduced(8, 1));
    kPorta_->setBounds(leftCol.removeFromTop(48).withSizeKeepingCentre(50, 48));
    spinPBRange_->setBounds(leftCol.removeFromTop(42).reduced(8, 1));
    leftCol.removeFromTop(4);

    auto wheelRow = leftCol.reduced(4, 2);
    auto pbZone = wheelRow.removeFromLeft(wheelRow.getWidth() / 2);
    pitchWheel_.setBounds(pbZone.reduced(5, 2));
    modWheel_.setBounds(wheelRow.reduced(5, 2));

    area.removeFromLeft(6);

    // Right sub-column: legato + note on, VELOCITY, MOD WHEEL
    auto topBar = area.removeFromTop(24);
    btnLegato_.setBounds(topBar.removeFromLeft(94).reduced(1, 2));

    area.removeFromTop(3);

    const int boxH = (area.getHeight() - 4) / 2;
    rectVelBox_ = area.removeFromTop(boxH);
    {
        auto velZone = rectVelBox_.reduced(2, 2);
        velZone.removeFromTop(14); // VELOCITY header
        const int r1H = (velZone.getHeight()) / 2;
        auto velRow1 = velZone.removeFromTop(r1H);
        kVelLvlA_->setBounds(velRow1.removeFromLeft(56));
        kVelLvlB_->setBounds(velRow1.removeFromLeft(56));
        kVelFEnv_->setBounds(velRow1.removeFromLeft(56));

        auto velRow2 = velZone;
        kVelAtk_->setBounds(velRow2.removeFromLeft(56));
        kVelShift_->setBounds(velRow2.removeFromLeft(56));
        kVelMod_->setBounds(velRow2.removeFromLeft(56));
        swVelTarget_.setBounds(velRow2.reduced(2, 4));
    }

    area.removeFromTop(4);

    rectMWBox_ = area;
    {
        auto mwZone = rectMWBox_.reduced(2, 2);
        mwZone.removeFromTop(14); // MOD WHEEL header
        const int r1H = (mwZone.getHeight()) / 2;
        auto mwRow1 = mwZone.removeFromTop(r1H);
        kMWIndex_->setBounds(mwRow1.removeFromLeft(56));

        auto mwRow2 = mwZone;
        kMWShift_->setBounds(mwRow2.removeFromLeft(56));
        kMWFilter_->setBounds(mwRow2.removeFromLeft(56));
        kMWMod_->setBounds(mwRow2.removeFromLeft(56));
        swMWTarget_.setBounds(mwRow2.reduced(2, 4));
    }
}

void GraintableSynthEditor::ContentRoot::layoutModulatorSection(juce::Rectangle<int> bounds, bool isModB)
{
    if (isModB) rectModB_ = bounds;
    else        rectModA_ = bounds;

    auto strip = bounds.removeFromLeft(18);
    auto& btnOn = isModB ? btnModBOn_ : btnModAOn_;
    btnOn.setBounds(strip.getX() + 2, strip.getY() + 5, 14, 14);

    auto area = bounds.reduced(5, 4);
    auto& btnOS = isModB ? btnModBOneShot_ : btnModAOneShot_;
    auto& btnSync = isModB ? btnModBSync_ : btnModASync_;
    auto& disp = isModB ? dispModB_ : dispModA_;
    auto& swTgt = isModB ? swModBTarget_ : swModATarget_;
    auto& kRate = isModB ? kModBRate_ : kModARate_;

    // Far right target rocker A-B
    swTgt.setBounds(area.removeFromRight(26).reduced(1, 14));
    area.removeFromRight(2);

    // Top half: recessed forest-green well holding CRT LCD + 1-shot & sync capsules
    auto topRow = area.removeFromTop(58);
    if (isModB) rectModBWells_ = topRow;
    else        rectModAWells_ = topRow;

    auto topInner = topRow.reduced(3, 3);
    disp.setBounds(topInner.removeFromLeft(134));
    topInner.removeFromLeft(6);
    const int btnW = std::min(48, (topInner.getWidth() - 4) / 2);
    btnOS.setBounds(topInner.removeFromLeft(btnW).withSizeKeepingCentre(btnW, 28));
    topInner.removeFromLeft(4);
    btnSync.setBounds(topInner.removeFromLeft(btnW).withSizeKeepingCentre(btnW, 28));

    area.removeFromTop(2);

    // Bottom half: Rate (yellow) + Destinations (teal)
    kRate->setBounds(area.removeFromLeft(50));
    area.removeFromLeft(2);

    if (!isModB)
    {
        const int kw = area.getWidth() / 3;
        kModAPitch_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(46, 52));
        kModAIndex_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(46, 52));
        kModAShift_->setBounds(area.withSizeKeepingCentre(46, 52));
    }
    else
    {
        const int kw = area.getWidth() / 4;
        kModBMotion_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(44, 52));
        kModBVol_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(44, 52));
        kModBFilter_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(44, 52));
        kModBModA_->setBounds(area.withSizeKeepingCentre(44, 52));
    }
}

void GraintableSynthEditor::ContentRoot::layoutFilterEnv(juce::Rectangle<int> bounds)
{
    rectFEnv_ = bounds;
    bounds.removeFromLeft(18); // FILTER ENV dark vertical strip
    auto area = bounds.reduced(5, 4);

    // Right side: inv hardware small button + amt teal knob
    auto rightSide = area.removeFromRight(62);
    btnFEnvInv_.setBounds(rightSide.removeFromTop(34).withSizeKeepingCentre(42, 28));
    rightSide.removeFromTop(8);
    kFEnvAmt_->setBounds(rightSide.withSizeKeepingCentre(50, 56));

    area.removeFromRight(5);

    // Left dark forest-green recessed ADSR well
    rectFEnvWell_ = area;
    auto inner = area.reduced(4, 3);
    const int fw = inner.getWidth() / 4;
    slFEnvAtk_->setBounds(inner.removeFromLeft(fw));
    slFEnvDec_->setBounds(inner.removeFromLeft(fw));
    slFEnvSus_->setBounds(inner.removeFromLeft(fw));
    slFEnvRel_->setBounds(inner);
}

void GraintableSynthEditor::ContentRoot::layoutOscillatorSection(juce::Rectangle<int> bounds, bool isOscB)
{
    if (isOscB) rectOscB_ = bounds;
    else        rectOscA_ = bounds;

    auto strip = bounds.removeFromLeft(18);
    auto& btnOn = isOscB ? btnOscBOn_ : btnOscAOn_;
    btnOn.setBounds(strip.getX() + 2, strip.getY() + 5, 14, 14);

    auto area = bounds.reduced(6, 4);
    auto& disp = isOscB ? dispOscB_ : dispOscA_;
    auto& slIdx = isOscB ? slIndexB_ : slIndexA_;
    auto& kMot = isOscB ? kMotionB_ : kMotionA_;
    auto& kShf = isOscB ? kShiftB_ : kShiftA_;
    auto& kOct = isOscB ? kOctB_ : kOctA_;
    auto& kSem = isOscB ? kSemiB_ : kSemiA_;
    auto& kCnt = isOscB ? kCentB_ : kCentA_;
    auto& sA = isOscB ? slAtkB_ : slAtkA_;
    auto& sD = isOscB ? slDecB_ : slDecA_;
    auto& sS = isOscB ? slSusB_ : slSusA_;
    auto& sR = isOscB ? slRelB_ : slRelA_;
    auto& sV = isOscB ? slVolB_ : slVolA_;

    // Far right: separate "vol" fader directly on faceplate (outside green ADSR well!)
    sV->setBounds(area.removeFromRight(32).reduced(2, 2));
    area.removeFromRight(6);

    // Dark green recessed well for A D S R
    auto adsrWell = area.removeFromRight(120);
    if (isOscB) rectOscBWells_ = adsrWell;
    else        rectOscAWells_ = adsrWell;

    auto wellInner = adsrWell.reduced(4, 3);
    const int fw = wellInner.getWidth() / 4;
    sA->setBounds(wellInner.removeFromLeft(fw));
    sD->setBounds(wellInner.removeFromLeft(fw));
    sS->setBounds(wellInner.removeFromLeft(fw));
    sR->setBounds(wellInner);

    area.removeFromRight(8);

    // Left zone: Single-line green LCD + (Motion + Index groove) + (Shift, Oct, Semi, Cent)
    disp.setBounds(area.removeFromTop(28));
    area.removeFromTop(4);

    auto midRow = area.removeFromTop(52);
    kMot->setBounds(midRow.removeFromLeft(50));
    midRow.removeFromLeft(4);
    auto idxBox = midRow.reduced(0, 6);
    idxBox.removeFromBottom(12); // "index" label painted underneath
    slIdx.setBounds(idxBox);

    area.removeFromTop(2);
    auto botRow = area;
    const int kw = botRow.getWidth() / 4;
    kShf->setBounds(botRow.removeFromLeft(kw));
    kOct->setBounds(botRow.removeFromLeft(kw));
    kSem->setBounds(botRow.removeFromLeft(kw));
    kCnt->setBounds(botRow);
}

void GraintableSynthEditor::ContentRoot::layoutProcessingAndOut(juce::Rectangle<int> bounds)
{
    // Left vertical routing spine (26px) spanning height of Osc A + Osc B
    rectRoute_ = bounds.removeFromLeft(26);
    routingPanel_.setBounds(rectRoute_);

    const int halfH = bounds.getHeight() / 2;
    auto midRow = bounds.removeFromTop(halfH);
    auto botRow = bounds;

    // Middle Row: SHAPER (142) + Pipe (14) + FILTER A (224, aligns with FILTER ENV above!)
    rectShaper_ = midRow.removeFromLeft(142);
    rectPipe_   = midRow.removeFromLeft(14);
    rectFltA_   = midRow;

    // Shaper controls
    {
        auto s = rectShaper_;
        btnShaperOn_.setBounds(s.getX() + 2, s.getY() + 5, 14, 14);
        s.removeFromLeft(18);
        auto inner = s.reduced(4, 5);
        shaperModeLED_.setBounds(inner.removeFromLeft(62));
        kShaperAmt_->setBounds(inner.withSizeKeepingCentre(46, 56));
    }

    // Bottom Row: FILTER B (242) + OUTPUT (138)
    rectFltB_ = botRow.removeFromLeft(242);
    rectOut_  = botRow;

    // Upward Bridge Arrow (FB -> SHAPER) perched at the seam between Shaper and Filter B
    rectBridge_ = juce::Rectangle<int>(rectShaper_.getX(), rectFltB_.getY() - 12, rectShaper_.getWidth(), 22);
    filterBridge_.setBounds(rectBridge_);

    auto layoutFlt = [](juce::Rectangle<int> r,
                        juce::Rectangle<int>& podRect,
                        juce::ToggleButton& on, juce::ToggleButton& env, juce::ToggleButton& kbd,
                        ui::ModeSelectorLEDGroup& modes, ui::LabeledKnob& res, ui::LabeledKnob& freq)
    {
        on.setBounds(r.getX() + 2, r.getY() + 5, 14, 14);
        r.removeFromLeft(18);
        auto inner = r.reduced(5, 5);

        modes.setBounds(inner.removeFromLeft(62));
        inner.removeFromLeft(4);

        auto btnRow = inner.removeFromTop(30);
        const int bw = std::min(44, (btnRow.getWidth() - 4) / 2);
        env.setBounds(btnRow.removeFromLeft(bw).withSizeKeepingCentre(bw, 28));
        btnRow.removeFromLeft(6);
        kbd.setBounds(btnRow.removeFromLeft(bw).withSizeKeepingCentre(bw, 28));

        inner.removeFromTop(4);

        // Dark forest-green recessed pod strictly behind the rotary knob circles
        podRect = inner.withTrimmedBottom(26).reduced(3, 5);

        auto knobZone = inner.withTrimmedBottom(2);
        auto resCol = knobZone.removeFromLeft(50);
        const auto freqBox = knobZone.withSizeKeepingCentre(72, 78);
        freq.setBounds(freqBox);
        res.setBounds(resCol.withSizeKeepingCentre(50, 62).withBottomY(freqBox.getBottom()));
    };

    layoutFlt(rectFltA_, rectFltAPod_, btnFltAOn_, btnFltAEnv_, btnFltAKbd_, fltAModeLED_, *kFltARes_, *kFltAFreq_);
    layoutFlt(rectFltB_, rectFltBPod_, btnFltBOn_, btnFltBEnv_, btnFltBKbd_, fltBModeLED_, *kFltBRes_, *kFltBFreq_);

    // Output (Stereo Meter on left + Dark Spread knob top + Yellow Volume knob bottom)
    {
        auto a = rectOut_.reduced(6, 5);
        rectMeter_ = a.removeFromLeft(20).reduced(2, 22);
        a.removeFromLeft(4);
        kMasterSpread_->setBounds(a.removeFromTop(62).withSizeKeepingCentre(54, 58));
        a.removeFromTop(4);
        kMasterVol_->setBounds(a.withSizeKeepingCentre(72, 74));
    }
}

void GraintableSynthEditor::ContentRoot::resized()
{
    auto area = getLocalBounds();
    bgDirty_ = true;

    if (keyboardVisible_)
    {
        auto keysStrip = area.removeFromBottom(62).reduced(18, 4);
        rectKeys_ = keysStrip;
        auto octPanel = keysStrip.removeFromLeft(134).reduced(4, 3);
        auto octBtns = octPanel.removeFromBottom(21);
        octDownBtn_.setBounds(octBtns.removeFromLeft(octBtns.getWidth() / 2).reduced(1));
        octUpBtn_.setBounds(octBtns.reduced(1));
        keyboardComp_.setBounds(keysStrip.reduced(2, 2));
    }
    else
    {
        rectKeys_ = {};
        // Keep bounds valid offscreen so MidiKeyboardComponent QWERTY handler remains active
        keyboardComp_.setBounds(0, kExpandedHeight + 10, kBaseWidth, 40);
    }

    // Left rack ear (28px, contains MALSTROM 1 tape) & Right rack ear (18px) + top/bottom 5px rails
    area.removeFromLeft(28);
    area.removeFromRight(18);
    area.reduce(0, 5); // Now 1194 x 440 faceplate!

    // Top Row (h = 124): [Malström Header 342] [MOD A 304] [MOD B 324] [FILTER ENV 224]
    auto topRow = area.removeFromTop(124);
    presetBar_.setBounds(topRow.removeFromLeft(342));
    layoutModulatorSection(topRow.removeFromLeft(304), false);
    layoutModulatorSection(topRow.removeFromLeft(324), true);
    layoutFilterEnv(topRow);

    // Lower Rows (h = 316): [Play/Vel/MW 342] [OSC A/B 446] [Routing+Shaper/Filters/Out 406]
    layoutPlayColumn(area.removeFromLeft(342));

    auto oscCol = area.removeFromLeft(446);
    const int oscH = oscCol.getHeight() / 2;
    layoutOscillatorSection(oscCol.removeFromTop(oscH), false);
    layoutOscillatorSection(oscCol, true);

    layoutProcessingAndOut(area);
}

void GraintableSynthEditor::ContentRoot::rebuildBackgroundCache()
{
    const int w = std::max(1, getWidth());
    const int h = std::max(1, getHeight());
    bgCache_ = juce::Image(juce::Image::ARGB, w, h, true);
    juce::Graphics g(bgCache_);

    const float rackH = static_cast<float>(keyboardVisible_ ? (h - 62) : h);
    g.fillAll(ui::Palette::rackChassis);

    // Textured dark green-olive Rack Ears left (28px) & right (18px)
    ui::fillTexturedPlate(g, { 0.0f, 0.0f, 28.0f, rackH }, ui::Palette::rackEar, ui::Palette::rackEarDark, 0.055f, 0x101u);
    ui::fillTexturedPlate(g, { static_cast<float>(w - 18), 0.0f, 18.0f, rackH }, ui::Palette::rackEar, ui::Palette::rackEarDark, 0.055f, 0x202u);

    auto drawScrew = [&](float cx, float cy)
    {
        g.setColour(ui::Palette::lcdBg);
        g.fillEllipse(cx - 4.8f, cy - 4.8f, 9.6f, 9.6f);
        g.setColour(ui::Palette::knobRing);
        g.drawEllipse(cx - 4.3f, cy - 4.3f, 8.6f, 8.6f, 1.0f);
        g.drawLine(cx - 2.8f, cy - 1.8f, cx + 2.8f, cy + 1.8f, 1.3f);
    };
    drawScrew(10.0f, 16.0f);
    drawScrew(static_cast<float>(w - 9), 16.0f);
    drawScrew(10.0f, rackH - 16.0f);
    drawScrew(static_cast<float>(w - 9), rackH - 16.0f);

    // Iconic worn cream-ivory tape label "MALSTROM 1" on left rack ear
    {
        const auto tape = juce::Rectangle<float>(4.5f, rackH * 0.28f, 19.0f, rackH * 0.44f);
        g.setColour(juce::Colours::black.withAlpha(0.42f));
        g.fillRoundedRectangle(tape.translated(1.0f, 1.5f), 2.5f);
        ui::fillTexturedPlate(g, tape, ui::Palette::tapeCream, ui::Palette::tapeCream.darker(0.08f), 0.03f, 0x55au);
        g.setColour(ui::Palette::borderDark);
        g.drawRoundedRectangle(tape, 2.0f, 0.8f);

        juce::Graphics::ScopedSaveState ss(g);
        const float cx = tape.getCentreX();
        const float cy = tape.getCentreY();
        g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, cx, cy));
        g.setColour(ui::Palette::labelDark);
        g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
        g.drawText("MALSTROM 1", static_cast<int>(cx - 75), static_cast<int>(cy - 9), 150, 18, juce::Justification::centred);
    }

    // Textured brushed sage-olive main hardware faceplate
    const auto plate = juce::Rectangle<float>(28.0f, 5.0f, static_cast<float>(w - 46), rackH - 10.0f);
    ui::fillTexturedPlate(g, plate, ui::Palette::faceplateTop, ui::Palette::faceplateBottom, 0.045f, 0x7712u);
    ui::drawBevelGroove(g, plate, false);

    // Module outlines & vertical dark olive-green strips
    auto drawModule = [&](juce::Rectangle<int> r, const juce::String& title, bool hasPowerBtn)
    {
        if (r.isEmpty()) return;
        const auto rf = r.toFloat();
        g.setColour(ui::Palette::borderDark);
        g.drawRect(rf, 1.0f);
        g.setColour(ui::Palette::borderLight.withAlpha(0.38f));
        g.drawHorizontalLine(r.getY() + 1, rf.getX() + 1.0f, rf.getRight() - 1.0f);

        if (title.isNotEmpty())
        {
            const auto strip = rf.withWidth(18.0f);
            ui::fillTexturedPlate(g, strip, ui::Palette::stripGreen, ui::Palette::stripGreenDark, 0.03f, 0x3311u);
            g.setColour(ui::Palette::borderDark);
            g.drawVerticalLine(r.getX() + 18, rf.getY(), rf.getBottom());

            juce::Graphics::ScopedSaveState ss(g);
            const float topOff = hasPowerBtn ? 20.0f : 4.0f;
            const auto textZone = strip.withTrimmedTop(topOff);
            const float cx = textZone.getCentreX();
            const float cy = textZone.getCentreY();
            g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, cx, cy));
            g.setColour(ui::Palette::labelLight);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(title, static_cast<int>(cx - textZone.getHeight() * 0.5f),
                       static_cast<int>(cy - 8), static_cast<int>(textZone.getHeight()), 16,
                       juce::Justification::centred);
        }
    };

    drawModule(rectPlay_, "", false);
    drawModule(rectModA_, "MOD A", true);
    drawModule(rectModB_, "MOD B", true);
    drawModule(rectFEnv_, "FILTER ENV", false);
    drawModule(rectOscA_, "OSC A", true);
    drawModule(rectOscB_, "OSC B", true);
    drawModule(rectShaper_, "SHAPER", true);
    drawModule(rectFltA_, "FILTER A", true);
    drawModule(rectFltB_, "FILTER B", true);
    drawModule(rectOut_, "", false);

    // Recessed dark forest-green hardware wells (ADSR, MOD LCD pods, FILTER ENV, Filter res/freq pods)
    auto drawGreenWell = [&](juce::Rectangle<int> r, float corner = 3.0f)
    {
        if (r.isEmpty()) return;
        const auto rf = r.toFloat();
        ui::fillTexturedPlate(g, rf, ui::Palette::wellGreenTop, ui::Palette::wellGreenBot, 0.03f, 0x4482u);
        ui::drawBevelGroove(g, rf, true);
        juce::ignoreUnused(corner);
    };

    drawGreenWell(rectModAWells_);
    drawGreenWell(rectModBWells_);
    drawGreenWell(rectOscAWells_);
    drawGreenWell(rectOscBWells_);
    drawGreenWell(rectFEnvWell_);

    // Recessed oval dark-green pods behind Res + Freq knobs in Filter A & Filter B
    for (const auto& pod : { rectFltAPod_, rectFltBPod_ })
    {
        if (pod.isEmpty()) continue;
        const auto pf = pod.toFloat();
        g.setColour(ui::Palette::wellGreenBot);
        g.fillRoundedRectangle(pf, pf.getHeight() * 0.45f);
        g.setColour(ui::Palette::labelDark.withAlpha(0.7f));
        g.drawRoundedRectangle(pf, pf.getHeight() * 0.45f, 1.0f);
    }

    // Thick olive Shaper -> Filter A signal connector pipe
    {
        const float px = static_cast<float>(rectPipe_.getX());
        const float pw = static_cast<float>(rectPipe_.getWidth());
        const float py = static_cast<float>(rectPipe_.getY() + 26);
        juce::Path pipe;
        pipe.startNewSubPath(px, py - 10.0f);
        pipe.lineTo(px + pw, py);
        pipe.lineTo(px + pw, py + 40.0f);
        pipe.lineTo(px, py + 50.0f);
        pipe.closeSubPath();
        g.setColour(ui::Palette::stripGreen);
        g.fillPath(pipe);
        g.setColour(ui::Palette::borderDark);
        g.strokePath(pipe, juce::PathStrokeType(1.0f));
    }

    // Play column etched dividers + VELOCITY / MOD WHEEL titles
    {
        g.setColour(ui::Palette::borderDark.withAlpha(0.75f));
        g.drawHorizontalLine(rectVelBox_.getY(), static_cast<float>(rectVelBox_.getX()), static_cast<float>(rectVelBox_.getRight()));
        g.drawHorizontalLine(rectMWBox_.getY(),  static_cast<float>(rectMWBox_.getX()),  static_cast<float>(rectMWBox_.getRight()));
        g.drawVerticalLine(rectPlay_.getX() + 104, static_cast<float>(rectPlay_.getY() + 4), static_cast<float>(rectPlay_.getBottom() - 4));

        g.setColour(ui::Palette::labelDark);
        g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
        g.drawText("note on", rectPlay_.getX() + 216, rectPlay_.getY() + 8, 56, 16, juce::Justification::centredLeft);
        g.drawText("VELOCITY",  rectVelBox_.getX(), rectVelBox_.getY() + 1, rectVelBox_.getWidth() - 4, 14, juce::Justification::centredRight);
        g.drawText("MOD WHEEL", rectMWBox_.getX(),  rectMWBox_.getY() + 1,  rectMWBox_.getWidth() - 4,  14, juce::Justification::centredRight);
    }

    // "index" silkscreen label centered under Osc A / Osc B horizontal index sliders
    g.setColour(ui::Palette::labelDark);
    g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    g.drawText("index", rectOscA_.getX() + 74, rectOscA_.getY() + 75, 180, 13, juce::Justification::centred);
    g.drawText("index", rectOscB_.getX() + 74, rectOscB_.getY() + 75, 180, 13, juce::Justification::centred);

    // Stereo meter dark housing in Output section
    if (!rectMeter_.isEmpty())
    {
        g.setColour(ui::Palette::lcdBg);
        g.fillRoundedRectangle(rectMeter_.toFloat(), 2.0f);
        ui::drawBevelGroove(g, rectMeter_.toFloat(), true);
    }

    // Bottom keyboard drawer chrome (when expanded)
    if (keyboardVisible_ && !rectKeys_.isEmpty())
    {
        g.setColour(ui::Palette::panelDark);
        g.fillRoundedRectangle(rectKeys_.toFloat(), 3.0f);
        g.setColour(ui::Palette::borderDark);
        g.drawRoundedRectangle(rectKeys_.toFloat(), 3.0f, 1.0f);
    }

    bgDirty_ = false;
}

void GraintableSynthEditor::ContentRoot::paint(juce::Graphics& g)
{
    if (bgDirty_ || bgCache_.isNull() || bgCache_.getWidth() != getWidth() || bgCache_.getHeight() != getHeight())
        rebuildBackgroundCache();

    g.drawImageAt(bgCache_, 0, 0);

    // Live "note on" amber LED beside legato
    {
        const float ledX = static_cast<float>(rectPlay_.getX() + 208);
        const float ledY = static_cast<float>(rectPlay_.getY() + 16);
        g.setColour(ui::Palette::labelDark);
        g.fillEllipse(ledX - 4.0f, ledY - 4.0f, 8.0f, 8.0f);
        g.setColour(noteOnGlow_ > 0.05f ? ui::Palette::amberBright : ui::Palette::amberDim);
        g.fillEllipse(ledX - 2.8f, ledY - 2.8f, 5.6f, 5.6f);
    }

    // Live vertical segmented stereo LED bar meter in bottom-right Output section (matching reference!)
    if (!rectMeter_.isEmpty())
    {
        const auto m = rectMeter_.toFloat().reduced(3.0f, 4.0f);
        constexpr int numSegs = 12;
        const float segH = (m.getHeight() - static_cast<float>(numSegs - 1)) / static_cast<float>(numSegs);
        const float colW = (m.getWidth() - 2.0f) * 0.5f;

        for (int ch = 0; ch < 2; ++ch)
        {
            const float lvl = std::clamp(ch == 0 ? peakLeft_ : peakRight_, 0.0f, 1.0f);
            const float cx = m.getX() + static_cast<float>(ch) * (colW + 2.0f);
            const int litCount = static_cast<int>(std::round(lvl * static_cast<float>(numSegs)));

            for (int s = 0; s < numSegs; ++s)
            {
                const float sy = m.getBottom() - static_cast<float>(s + 1) * (segH + 1.0f);
                const bool lit = (s < litCount);
                juce::Colour col = (s >= numSegs - 2) ? ui::Palette::ledRed
                                 : (s >= numSegs - 4 ? ui::Palette::amberBright : ui::Palette::lcdGreen);
                g.setColour(lit ? col : ui::Palette::lcdGrid.darker(0.3f));
                g.fillRect(cx, sy, colW, segH);
            }
        }
    }

    // Keyboard drawer octave readout when open
    if (keyboardVisible_ && !rectKeys_.isEmpty())
    {
        const auto octLcd = juce::Rectangle<int>(rectKeys_.getX() + 6, rectKeys_.getY() + 4, 124, 22);
        g.setColour(ui::Palette::lcdBg);
        g.fillRoundedRectangle(octLcd.toFloat(), 2.0f);
        g.setColour(ui::Palette::lcdGreen);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("KEYS: A-K | OCT C" + juce::String(qwertyOctave_), octLcd.reduced(4, 0), juce::Justification::centred);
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
    constrainer_.setSizeLimits(930, 338, 1860, 675);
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
    constrainer_.setSizeLimits(930, visible ? 387 : 338, 1860, visible ? 774 : 675);

    const int curW = std::max(930, getWidth());
    const int newH = static_cast<int>(std::lround(static_cast<double>(curW) * static_cast<double>(logicalH) / static_cast<double>(kBaseWidth)));
    setSize(curW, newH);
}

bool GraintableSynthEditor::keyPressed(const juce::KeyPress& key)
{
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
