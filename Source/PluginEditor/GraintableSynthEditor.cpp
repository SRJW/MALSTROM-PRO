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
        arr.add(juce::String(dsp::MultiModeFilter::getModeName(static_cast<dsp::FilterMode>(i))).toLowerCase());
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
GraintableSynthEditor::ContentRoot::ContentRoot(GraintableSynthProcessor& proc)
    : processor_(proc),
      apvts_(proc.getAPVTS()),
      presetBar_(proc),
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

    auto makeVSlider = [this](const char* id, const juce::String& lbl, const juce::String& tip)
    {
        auto s = std::make_unique<ui::LabeledVerticalSlider>(apvts_, id, lbl, tip);
        addAndMakeVisible(*s);
        return s;
    };

    // Play & MIDI Left Column
    spinPoly_ = std::make_unique<ui::NumericSpinnerDisplay>(
        apvts_, params::playPolyphony, "polyphony", 1, 16, "Maximum Polyphony (1-16 voices)");
    addAndMakeVisible(*spinPoly_);
    kPorta_   = makeKnob(params::playPorta, "portamento", "Portamento pitch glide time", false, 0);
    spinPBRange_ = std::make_unique<ui::NumericSpinnerDisplay>(
        apvts_, params::playPBRange, "range", 0, 24, "Pitch Bend Range in semitones (0-24)");
    addAndMakeVisible(*spinPBRange_);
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
    slAtkA_   = makeVSlider(params::oscAAttack, "A", "Osc A Amp Attack");
    slDecA_   = makeVSlider(params::oscADecay, "D", "Osc A Amp Decay");
    slSusA_   = makeVSlider(params::oscASustain, "S", "Osc A Amp Sustain");
    slRelA_   = makeVSlider(params::oscARelease, "R", "Osc A Amp Release");
    slVolA_   = makeVSlider(params::oscAVol, "vol", "Osc A Output Level");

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
    slAtkB_   = makeVSlider(params::oscBAttack, "A", "Osc B Amp Attack");
    slDecB_   = makeVSlider(params::oscBDecay, "D", "Osc B Amp Decay");
    slSusB_   = makeVSlider(params::oscBSustain, "S", "Osc B Amp Sustain");
    slRelB_   = makeVSlider(params::oscBRelease, "R", "Osc B Amp Release");
    slVolB_   = makeVSlider(params::oscBVol, "vol", "Osc B Output Level");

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
    kFltARes_  = makeKnob(params::fltARes, "res", "Filter A Resonance / Comb Feedback / AM Mix", false, 2);
    kFltBFreq_ = makeKnob(params::fltBFreq, "freq", "Filter B Cutoff / AM Carrier Frequency (20 Hz - 20 kHz)", false, 0);
    kFltBRes_  = makeKnob(params::fltBRes, "res", "Filter B Resonance / Comb Feedback / AM Mix", false, 2);

    slFEnvAtk_ = makeVSlider(params::fenvAttack, "A", "Filter Envelope Attack");
    slFEnvDec_ = makeVSlider(params::fenvDecay, "D", "Filter Envelope Decay");
    slFEnvSus_ = makeVSlider(params::fenvSustain, "S", "Filter Envelope Sustain");
    slFEnvRel_ = makeVSlider(params::fenvRelease, "R", "Filter Envelope Release");
    btnFEnvInv_.setTooltip("Invert Filter Envelope polarity");
    addAndMakeVisible(btnFEnvInv_);
    attFEnvInv_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fenvInvert, btnFEnvInv_);
    kFEnvAmt_   = makeKnob(params::fenvAmount, "amt", "Filter Envelope Depth", false, 3);

    // Output
    kMasterSpread_ = makeKnob(params::masterSpread, "spread", "Stereo Spread between Channel A (L) and Channel B (R)", false, 2);
    kMasterVol_    = makeKnob(params::masterVol, "volume", "Master Output Volume", false, 0);

    // Interactive On-Screen & QWERTY Keyboard
    for (auto* btn : { &octDownBtn_, &octUpBtn_ })
    {
        btn->setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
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
    addAndMakeVisible(keyboardComp_);

    for (auto* b : { &btnLegato_, &btnOscAOn_, &btnOscBOn_, &btnModAOn_, &btnModASync_, &btnModAOneShot_,
                     &btnModBOn_, &btnModBSync_, &btnModBOneShot_, &btnShaperOn_,
                     &btnFltAOn_, &btnFltAKbd_, &btnFltAEnv_, &btnFltBOn_, &btnFltBKbd_, &btnFltBEnv_, &btnFEnvInv_ })
    {
        b->setWantsKeyboardFocus(false);
    }

    for (auto* pwr : { &btnOscAOn_, &btnOscBOn_, &btnModAOn_, &btnModBOn_, &btnShaperOn_, &btnFltAOn_, &btnFltBOn_ })
        pwr->getProperties().set("powerSquare", true);

    setSize(kBaseWidth, kBaseHeight);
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
    presetBar_.updateTelemetry(snap);
    pitchWheel_.setExternalValue(snap.pitchBendNorm);
    modWheel_.setExternalValue(snap.modWheelNorm);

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
    auto area = bounds.reduced(6, 4);

    // Left sub-column: polyphony, portamento, range, pitch/mod wheels
    auto leftCol = area.removeFromLeft(102);
    spinPoly_->setBounds(leftCol.removeFromTop(52).reduced(8, 2));
    kPorta_->setBounds(leftCol.removeFromTop(66).withSizeKeepingCentre(64, 62));
    spinPBRange_->setBounds(leftCol.removeFromTop(52).reduced(8, 2));
    leftCol.removeFromTop(4);

    auto wheelRow = leftCol;
    wheelRow.removeFromBottom(14); // "PB" & "MOD" labels
    auto pbZone = wheelRow.removeFromLeft(wheelRow.getWidth() / 2);
    pitchWheel_.setBounds(pbZone.reduced(8, 4));
    modWheel_.setBounds(wheelRow.reduced(8, 4));

    area.removeFromLeft(6);

    // Right sub-column: legato/note-on, VELOCITY, MOD WHEEL
    auto topBar = area.removeFromTop(28);
    btnLegato_.setBounds(topBar.removeFromLeft(78).reduced(1, 3));

    area.removeFromTop(4);

    rectVelBox_ = area.removeFromTop(184);
    auto velZone = rectVelBox_.reduced(2, 4);
    velZone.removeFromTop(18); // VELOCITY header
    auto velRow1 = velZone.removeFromTop(74);
    kVelLvlA_->setBounds(velRow1.removeFromLeft(58));
    kVelLvlB_->setBounds(velRow1.removeFromLeft(58));
    kVelFEnv_->setBounds(velRow1.removeFromLeft(58));

    auto velRow2 = velZone.removeFromTop(74);
    kVelAtk_->setBounds(velRow2.removeFromLeft(52));
    kVelShift_->setBounds(velRow2.removeFromLeft(52));
    kVelMod_->setBounds(velRow2.removeFromLeft(52));
    swVelTarget_.setBounds(velRow2.reduced(2, 8));

    area.removeFromTop(6);

    rectMWBox_ = area;
    auto mwZone = rectMWBox_.reduced(2, 4);
    mwZone.removeFromTop(18); // MOD WHEEL header
    auto mwRow1 = mwZone.removeFromTop(74);
    kMWIndex_->setBounds(mwRow1.removeFromLeft(58)); // "index" above "shift" just like Malström!

    auto mwRow2 = mwZone.removeFromTop(74);
    kMWShift_->setBounds(mwRow2.removeFromLeft(52));
    kMWFilter_->setBounds(mwRow2.removeFromLeft(52));
    kMWMod_->setBounds(mwRow2.removeFromLeft(52));
    swMWTarget_.setBounds(mwRow2.reduced(2, 8));
}

void GraintableSynthEditor::ContentRoot::layoutOscillatorSection(juce::Rectangle<int> bounds, bool isOscB)
{
    if (isOscB) rectOscB_ = bounds;
    else        rectOscA_ = bounds;

    auto strip = bounds.removeFromLeft(20);
    auto& btnOn = isOscB ? btnOscBOn_ : btnOscAOn_;
    btnOn.setBounds(strip.getX() + 3, strip.getY() + 6, 14, 14);

    auto area = bounds.reduced(6, 5);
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

    // Right side: 4 ADSR vertical faders + vertical Vol fader (exact Malström!)
    auto rightEnv = area.removeFromRight(120);
    const int faderW = rightEnv.getWidth() / 5;
    sA->setBounds(rightEnv.removeFromLeft(faderW).reduced(1));
    sD->setBounds(rightEnv.removeFromLeft(faderW).reduced(1));
    sS->setBounds(rightEnv.removeFromLeft(faderW).reduced(1));
    sR->setBounds(rightEnv.removeFromLeft(faderW).reduced(1));
    sV->setBounds(rightEnv.reduced(1));

    area.removeFromRight(6);

    // Top bar: Wide green LCD Graintable Display
    disp.setBounds(area.removeFromTop(38));

    area.removeFromTop(4);

    // Middle row: Motion yellow knob + horizontal Index slider
    auto midRow = area.removeFromTop(64);
    kMot->setBounds(midRow.removeFromLeft(56));
    auto idxBox = midRow.reduced(2, 10);
    idxBox.removeFromBottom(12); // "index" label painted underneath
    slIdx.setBounds(idxBox);

    area.removeFromTop(2);

    // Bottom row: Shift (teal), Octave, Semi, Cent (cream)
    auto botRow = area;
    const int kw = botRow.getWidth() / 4;
    kShf->setBounds(botRow.removeFromLeft(kw));
    kOct->setBounds(botRow.removeFromLeft(kw));
    kSem->setBounds(botRow.removeFromLeft(kw));
    kCnt->setBounds(botRow);
}

void GraintableSynthEditor::ContentRoot::layoutModulatorSection(juce::Rectangle<int> bounds, bool isModB)
{
    if (isModB) rectModB_ = bounds;
    else        rectModA_ = bounds;

    auto strip = bounds.removeFromLeft(20);
    auto& btnOn = isModB ? btnModBOn_ : btnModAOn_;
    btnOn.setBounds(strip.getX() + 3, strip.getY() + 6, 14, 14);

    auto area = bounds.reduced(6, 5);
    auto& btnOS = isModB ? btnModBOneShot_ : btnModAOneShot_;
    auto& btnSync = isModB ? btnModBSync_ : btnModASync_;
    auto& disp = isModB ? dispModB_ : dispModA_;
    auto& swTgt = isModB ? swModBTarget_ : swModATarget_;
    auto& kRate = isModB ? kModBRate_ : kModARate_;

    // Top row: Curve CRT LCD + 1-shot & sync silver pushbuttons
    auto topRow = area.removeFromTop(54);
    disp.setBounds(topRow.removeFromLeft(166));
    topRow.removeFromLeft(8);
    btnOS.setBounds(topRow.removeFromLeft(68).withSizeKeepingCentre(66, 22));
    topRow.removeFromLeft(4);
    btnSync.setBounds(topRow.withSizeKeepingCentre(64, 22));

    area.removeFromTop(4);

    // Bottom row: Rate (yellow), Destinations (teal), right A/B switch
    swTgt.setBounds(area.removeFromRight(28).reduced(1, 2));
    kRate->setBounds(area.removeFromLeft(58));
    area.removeFromLeft(4);

    if (!isModB)
    {
        const int kw = area.getWidth() / 3;
        kModAPitch_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(56, 60));
        kModAIndex_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(56, 60));
        kModAShift_->setBounds(area.withSizeKeepingCentre(56, 60));
    }
    else
    {
        const int kw = area.getWidth() / 4;
        kModBMotion_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(48, 60));
        kModBVol_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(48, 60));
        kModBFilter_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(48, 60));
        kModBModA_->setBounds(area.withSizeKeepingCentre(48, 60));
    }
}

void GraintableSynthEditor::ContentRoot::layoutProcessingColumn(juce::Rectangle<int> bounds)
{
    // Left vertical routing spine (24px) spanning height of Osc A + Osc B
    rectRoute_ = bounds.removeFromLeft(24);
    routingPanel_.setBounds(rectRoute_);

    // Top row: SHAPER + Pipe + FILTER A
    auto topRow = bounds.removeFromTop(194);
    rectShaper_ = topRow.removeFromLeft(126);
    rectPipe_   = topRow.removeFromLeft(14);
    rectFltA_   = topRow;

    // Shaper layout
    {
        auto s = rectShaper_;
        btnShaperOn_.setBounds(s.getX() + 3, s.getY() + 6, 14, 14);
        s.removeFromLeft(20);
        auto inner = s.reduced(4, 6);
        shaperModeLED_.setBounds(inner.removeFromLeft(58));
        kShaperAmt_->setBounds(inner.withSizeKeepingCentre(44, 62));
    }

    // Middle horizontal bridge (Filter B -> Shaper arrow)
    rectBridge_ = bounds.removeFromTop(20);
    filterBridge_.setBounds(rectBridge_);

    // Bottom row: FILTER B
    rectFltB_ = bounds;

    auto layoutFlt = [](juce::Rectangle<int> r,
                        juce::ToggleButton& on, juce::ToggleButton& env, juce::ToggleButton& kbd,
                        ui::ModeSelectorLEDGroup& modes, ui::LabeledKnob& res, ui::LabeledKnob& freq)
    {
        on.setBounds(r.getX() + 3, r.getY() + 6, 14, 14);
        r.removeFromLeft(20);
        auto inner = r.reduced(6, 6);

        // Left mode LED column + mode button
        modes.setBounds(inner.removeFromLeft(58));
        inner.removeFromLeft(4);

        // Right upper: env & kbd silver pushbuttons
        auto btnRow = inner.removeFromTop(26);
        const int bw = std::min(56, (btnRow.getWidth() - 4) / 2);
        env.setBounds(btnRow.removeFromLeft(bw).withSizeKeepingCentre(bw, 22));
        btnRow.removeFromLeft(4);
        kbd.setBounds(btnRow.removeFromLeft(bw).withSizeKeepingCentre(bw, 22));

        inner.removeFromTop(10);

        // Right lower: Res (small lime-yellow) left, Freq (large cream) right
        res.setBounds(inner.removeFromLeft(54).withSizeKeepingCentre(54, 64));
        freq.setBounds(inner.withSizeKeepingCentre(76, 84));
    };

    layoutFlt(rectFltA_, btnFltAOn_, btnFltAEnv_, btnFltAKbd_, fltAModeLED_, *kFltARes_, *kFltAFreq_);
    layoutFlt(rectFltB_, btnFltBOn_, btnFltBEnv_, btnFltBKbd_, fltBModeLED_, *kFltBRes_, *kFltBFreq_);
}

void GraintableSynthEditor::ContentRoot::layoutRightColumn(juce::Rectangle<int> bounds)
{
    rectFEnv_ = bounds.removeFromTop(308);
    rectOut_  = bounds;

    // Filter Env
    {
        auto a = rectFEnv_;
        a.removeFromLeft(20); // FILTER ENV dark vertical strip
        auto inner = a.reduced(6, 8);
        auto faders = inner.removeFromTop(190);
        const int fw = faders.getWidth() / 4;
        slFEnvAtk_->setBounds(faders.removeFromLeft(fw).reduced(1));
        slFEnvDec_->setBounds(faders.removeFromLeft(fw).reduced(1));
        slFEnvSus_->setBounds(faders.removeFromLeft(fw).reduced(1));
        slFEnvRel_->setBounds(faders.reduced(1));

        inner.removeFromTop(8);
        btnFEnvInv_.setBounds(inner.removeFromLeft(54).withSizeKeepingCentre(52, 22));
        kFEnvAmt_->setBounds(inner.withSizeKeepingCentre(62, 68));
    }

    // Master Spread & Volume
    {
        auto a = rectOut_.reduced(10, 8);
        kMasterSpread_->setBounds(a.removeFromTop(100).withSizeKeepingCentre(76, 84));
        a.removeFromTop(4);
        kMasterVol_->setBounds(a.withSizeKeepingCentre(92, 102));
    }
}

void GraintableSynthEditor::ContentRoot::resized()
{
    auto area = getLocalBounds();

    // Bottom Standalone PC Keyboard strip
    auto keysStrip = area.removeFromBottom(60).reduced(16, 4);
    rectKeys_ = keysStrip;
    auto octPanel = keysStrip.removeFromLeft(138).reduced(4, 3);
    auto octBtns = octPanel.removeFromBottom(21);
    octDownBtn_.setBounds(octBtns.removeFromLeft(octBtns.getWidth() / 2).reduced(1));
    octUpBtn_.setBounds(octBtns.reduced(1));
    keyboardComp_.setBounds(keysStrip.reduced(2, 2));

    // Rack rails left & right (16px) + top/bottom 4px bezel
    area.reduce(16, 4);

    // Far left vertical Malström 1 nameplate strip (18px)
    area.removeFromLeft(18);

    // Column 1 (Left, 310px): Malström Moss Header (132px) + Play/Velocity/ModWheel (408px)
    auto col1 = area.removeFromLeft(310);
    presetBar_.setBounds(col1.removeFromTop(132));
    layoutPlayColumn(col1);

    // Column 4 (Far Right, 148px): Filter Env + Spread + Volume
    auto col4 = area.removeFromRight(148);
    layoutRightColumn(col4);

    // Remaining 712px split cleanly into Col 2 (Osc/Mod A: 356px) and Col 3 (Mod B / Shaper / Filters: 356px)
    auto col2 = area.removeFromLeft(area.getWidth() / 2);
    auto col3 = area;

    // Col 2: Mod A (132px) + Osc A (204px) + Osc B (204px)
    layoutModulatorSection(col2.removeFromTop(132), false);
    const int oscH = col2.getHeight() / 2;
    layoutOscillatorSection(col2.removeFromTop(oscH), false);
    layoutOscillatorSection(col2, true);

    // Col 3: Mod B (132px) + Routing/Shaper/Filters (408px)
    layoutModulatorSection(col3.removeFromTop(132), true);
    layoutProcessingColumn(col3);
}

void GraintableSynthEditor::ContentRoot::paint(juce::Graphics& g)
{
    const auto full = getLocalBounds().toFloat();
    g.setColour(ui::Palette::rackChassis);
    g.fillRect(full);

    // Left & right metallic rack ears (16px) + screws
    g.setColour(ui::Palette::rackEar);
    g.fillRect(0.0f, 0.0f, 16.0f, full.getHeight() - 60.0f);
    g.fillRect(full.getWidth() - 16.0f, 0.0f, 16.0f, full.getHeight() - 60.0f);

    auto drawScrew = [&](float cx, float cy)
    {
        g.setColour(ui::Palette::lcdBg);
        g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
        g.setColour(ui::Palette::knobRing);
        g.drawEllipse(cx - 4.5f, cy - 4.5f, 9.0f, 9.0f, 1.0f);
        g.drawLine(cx - 3.0f, cy - 2.0f, cx + 3.0f, cy + 2.0f, 1.3f);
    };
    drawScrew(8.0f, 20.0f);
    drawScrew(full.getWidth() - 8.0f, 20.0f);
    drawScrew(8.0f, full.getHeight() - 78.0f);
    drawScrew(full.getWidth() - 8.0f, full.getHeight() - 78.0f);

    // Industrial brushed sage-green main faceplate inside rack rails
    const auto plate = juce::Rectangle<float>(16.0f, 4.0f, full.getWidth() - 32.0f, full.getHeight() - 64.0f);
    juce::ColourGradient faceGrad(ui::Palette::faceplateTop, 0.0f, plate.getY(),
                                  ui::Palette::faceplateBottom, 0.0f, plate.getBottom(), false);
    g.setGradientFill(faceGrad);
    g.fillRect(plate);
    g.setColour(ui::Palette::borderDark);
    g.drawRect(plate, 1.2f);

    // Left vertical nameplate strip ("MALSTRÖM 1")
    const auto nameStrip = juce::Rectangle<float>(16.0f, 4.0f, 18.0f, plate.getHeight());
    g.setColour(ui::Palette::panelInset);
    g.fillRect(nameStrip);
    g.setColour(ui::Palette::borderDark);
    g.drawVerticalLine(34, plate.getY(), plate.getBottom());

    {
        juce::Graphics::ScopedSaveState ss(g);
        const float cx = nameStrip.getCentreX();
        const float cy = nameStrip.getCentreY();
        g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, cx, cy));
        g.setColour(ui::Palette::labelDark);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText("MALSTROM 1", static_cast<int>(cx - 70), static_cast<int>(cy - 9), 140, 18, juce::Justification::centred);
    }

    // Etched module borders & dark olive-green vertical title strips with rotated labels
    auto drawModuleOutlineAndStrip = [&](juce::Rectangle<int> r, const juce::String& verticalTitle, bool hasPowerButton)
    {
        const auto rf = r.toFloat();
        g.setColour(ui::Palette::borderDark);
        g.drawRect(rf, 1.0f);
        g.setColour(ui::Palette::borderLight.withAlpha(0.35f));
        g.drawHorizontalLine(r.getY() + 1, rf.getX() + 1.0f, rf.getRight() - 1.0f);

        if (verticalTitle.isNotEmpty())
        {
            const auto strip = rf.withWidth(20.0f);
            juce::ColourGradient sg(ui::Palette::stripGreen, strip.getX(), strip.getY(),
                                    ui::Palette::stripGreenDark, strip.getRight(), strip.getBottom(), false);
            g.setGradientFill(sg);
            g.fillRect(strip);
            g.setColour(ui::Palette::borderDark);
            g.drawVerticalLine(r.getX() + 20, rf.getY(), rf.getBottom());

            juce::Graphics::ScopedSaveState ss(g);
            const float topOff = hasPowerButton ? 22.0f : 4.0f;
            const auto textZone = strip.withTrimmedTop(topOff);
            const float cx = textZone.getCentreX();
            const float cy = textZone.getCentreY();
            g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, cx, cy));
            g.setColour(ui::Palette::labelLight);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(verticalTitle, static_cast<int>(cx - textZone.getHeight() * 0.5f),
                       static_cast<int>(cy - 9), static_cast<int>(textZone.getHeight()), 18,
                       juce::Justification::centred);
        }
    };

    drawModuleOutlineAndStrip(rectPlay_, "", false);
    drawModuleOutlineAndStrip(rectModA_, "MOD A", true);
    drawModuleOutlineAndStrip(rectModB_, "MOD B", true);
    drawModuleOutlineAndStrip(rectOscA_, "OSC A", true);
    drawModuleOutlineAndStrip(rectOscB_, "OSC B", true);
    drawModuleOutlineAndStrip(rectShaper_, "SHAPER", true);
    drawModuleOutlineAndStrip(rectFltA_, "FILTER A", true);
    drawModuleOutlineAndStrip(rectFltB_, "FILTER B", true);
    drawModuleOutlineAndStrip(rectFEnv_, "FILTER ENV", false);
    drawModuleOutlineAndStrip(rectOut_, "", false);

    // Angled olive connector pipe from SHAPER into FILTER A
    {
        const float px = static_cast<float>(rectPipe_.getX());
        const float pw = static_cast<float>(rectPipe_.getWidth());
        const float py = static_cast<float>(rectPipe_.getY() + 34);
        juce::Path pipe;
        pipe.startNewSubPath(px, py - 12.0f);
        pipe.lineTo(px + pw, py);
        pipe.lineTo(px + pw, py + 44.0f);
        pipe.lineTo(px, py + 56.0f);
        pipe.closeSubPath();
        g.setColour(ui::Palette::stripGreen);
        g.fillPath(pipe);
        g.setColour(ui::Palette::borderDark);
        g.strokePath(pipe, juce::PathStrokeType(1.0f));
    }

    // Play column internal silkscreen dividers, "note on" LED, Velocity/MW headers & wheel labels
    {
        const float velTop = static_cast<float>(rectVelBox_.getY());
        const float mwTop  = static_cast<float>(rectMWBox_.getY());
        g.setColour(ui::Palette::borderDark.withAlpha(0.75f));
        g.drawHorizontalLine(static_cast<int>(velTop), static_cast<float>(rectVelBox_.getX()), static_cast<float>(rectVelBox_.getRight()));
        g.drawHorizontalLine(static_cast<int>(mwTop),  static_cast<float>(rectMWBox_.getX()),  static_cast<float>(rectMWBox_.getRight()));
        g.drawVerticalLine(rectPlay_.getX() + 109, static_cast<float>(rectPlay_.getY() + 4), static_cast<float>(rectPlay_.getBottom() - 4));

        // "note on" amber LED indicator beside legato
        const float ledX = static_cast<float>(rectPlay_.getX() + 204);
        const float ledY = static_cast<float>(rectPlay_.getY() + 18);
        g.setColour(ui::Palette::labelDark);
        g.fillEllipse(ledX - 4.2f, ledY - 4.2f, 8.4f, 8.4f);
        g.setColour(noteOnGlow_ > 0.05f ? ui::Palette::amberBright : ui::Palette::amberDim);
        g.fillEllipse(ledX - 3.0f, ledY - 3.0f, 6.0f, 6.0f);

        g.setColour(ui::Palette::labelDark);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("note on", rectPlay_.getX() + 212, rectPlay_.getY() + 10, 56, 16, juce::Justification::centredLeft);

        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("VELOCITY",  rectVelBox_.getX(), rectVelBox_.getY() + 2, rectVelBox_.getWidth() - 4, 16, juce::Justification::centredRight);
        g.drawText("MOD WHEEL", rectMWBox_.getX(),  rectMWBox_.getY() + 2,  rectMWBox_.getWidth() - 4,  16, juce::Justification::centredRight);

        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.drawText("PB",  rectPlay_.getX() + 8,  rectPlay_.getBottom() - 18, 48, 14, juce::Justification::centred);
        g.drawText("MOD", rectPlay_.getX() + 56, rectPlay_.getBottom() - 18, 48, 14, juce::Justification::centred);
    }

    // "index" silkscreen label under Osc A & Osc B horizontal sliders
    g.setColour(ui::Palette::labelDark);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("index", rectOscA_.getX() + 82, rectOscA_.getY() + 94, 140, 14, juce::Justification::centred);
    g.drawText("index", rectOscB_.getX() + 82, rectOscB_.getY() + 94, 140, 14, juce::Justification::centred);

    // Bottom Standalone Keyboard Drawer
    g.setColour(ui::Palette::panelDark);
    g.fillRoundedRectangle(rectKeys_.toFloat(), 3.0f);
    g.setColour(ui::Palette::borderDark);
    g.drawRoundedRectangle(rectKeys_.toFloat(), 3.0f, 1.0f);

    const auto octLcd = juce::Rectangle<int>(rectKeys_.getX() + 6, rectKeys_.getY() + 4, 128, 22);
    g.setColour(ui::Palette::lcdBg);
    g.fillRoundedRectangle(octLcd.toFloat(), 2.5f);
    g.setColour(ui::Palette::lcdGreen);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("KEYS: A-K | OCT C" + juce::String(qwertyOctave_), octLcd.reduced(4, 0), juce::Justification::centred);
}

// ==============================================================================
// GraintableSynthEditor
// ==============================================================================
GraintableSynthEditor::GraintableSynthEditor(GraintableSynthProcessor& proc)
    : AudioProcessorEditor(&proc),
      processor_(proc),
      contentRoot_(proc)
{
    setLookAndFeel(&lookAndFeel_);
    addAndMakeVisible(contentRoot_);
    setWantsKeyboardFocus(true);

    constrainer_.setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    constrainer_.setSizeLimits(915, 458, 1830, 915);
    setConstrainer(&constrainer_);
    setResizable(true, true);
    setSize(kBaseWidth, kBaseHeight);

    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<GraintableSynthEditor>(this)]()
    {
        if (safeThis != nullptr && safeThis->isShowing())
            safeThis->contentRoot_.keyboardComp_.grabKeyboardFocus();
    });

    startTimerHz(30);
}

GraintableSynthEditor::~GraintableSynthEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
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
    const float scaleX = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    const float scaleY = static_cast<float>(getHeight()) / static_cast<float>(kBaseHeight);
    const float scale = std::min(scaleX, scaleY);

    contentRoot_.setSize(kBaseWidth, kBaseHeight);
    contentRoot_.setTransform(juce::AffineTransform::scale(scale));
    contentRoot_.setTopLeftPosition(0, 0);
}

} // namespace graintable
