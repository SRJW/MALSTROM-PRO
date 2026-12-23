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
        arr.add(dsp::MultiModeFilter::getModeName(static_cast<dsp::FilterMode>(i)));
    return arr;
}

juce::StringArray getShaperModeNames()
{
    juce::StringArray arr;
    for (int i = 0; i < static_cast<int>(dsp::ShaperMode::NumModes); ++i)
        arr.add(dsp::WaveShaper::getModeName(static_cast<dsp::ShaperMode>(i)));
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
      fltAModeLED_(apvts_, params::fltAMode, getFilterModeNames(), "Filter A Mode"),
      fltBModeLED_(apvts_, params::fltBMode, getFilterModeNames(), "Filter B Mode"),
      keyboardComp_(proc.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    addAndMakeVisible(presetBar_);

    auto makeKnob = [this](const char* id, const juce::String& lbl, const juce::String& tip, bool bipolar = false)
    {
        auto k = std::make_unique<ui::LabeledKnob>(apvts_, id, lbl, tip, bipolar);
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
        apvts_, params::playPolyphony, "POLYPHONY", 1, 16, "Maximum Polyphony (1-16 voices)");
    addAndMakeVisible(*spinPoly_);
    kPorta_   = makeKnob(params::playPorta, "PORTA", "Portamento pitch glide time");
    spinPBRange_ = std::make_unique<ui::NumericSpinnerDisplay>(
        apvts_, params::playPBRange, "RANGE", 0, 24, "Pitch Bend Range in semitones (0-24)");
    addAndMakeVisible(*spinPBRange_);
    btnLegato_.setTooltip("Legato: monophonic glide on overlapping notes, polyphonic on separated notes");
    addAndMakeVisible(btnLegato_);
    attLegato_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::playLegato, btnLegato_);

    addAndMakeVisible(pitchWheel_);
    addAndMakeVisible(modWheel_);

    kVelLvlA_  = makeKnob(params::velLvlA, "LVL A", "Velocity to Osc A Level", true);
    kVelLvlB_  = makeKnob(params::velLvlB, "LVL B", "Velocity to Osc B Level", true);
    kVelFEnv_  = makeKnob(params::velFEnv, "F.ENV", "Velocity to Filter Envelope Amount", true);
    kVelAtk_   = makeKnob(params::velAtk, "ATK", "Velocity to Amp Envelope Attack", true);
    kVelShift_ = makeKnob(params::velShift, "SHIFT", "Velocity to Graintable Shift", true);
    kVelMod_   = makeKnob(params::velMod, "MOD", "Velocity to Modulator Amounts", true);
    addAndMakeVisible(swVelTarget_);

    kMWIndex_  = makeKnob(params::mwIndex, "INDEX", "Mod Wheel to Graintable Index", true);
    kMWShift_  = makeKnob(params::mwShift, "SHIFT", "Mod Wheel to Graintable Shift", true);
    kMWFilter_ = makeKnob(params::mwFilter, "FILTER", "Mod Wheel to Filter Cutoff Frequency", true);
    kMWMod_    = makeKnob(params::mwMod, "MOD", "Mod Wheel to Modulator Amounts", true);
    addAndMakeVisible(swMWTarget_);

    // Osc A
    btnOscAOn_.setTooltip("Enable/Disable Oscillator A");
    addAndMakeVisible(btnOscAOn_);
    attOscAOn_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::oscAOn, btnOscAOn_);
    addAndMakeVisible(dispOscA_);
    slIndexA_.setSliderStyle(juce::Slider::LinearHorizontal);
    slIndexA_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 38, 16);
    slIndexA_.setColour(juce::Slider::textBoxBackgroundColourId, ui::Palette::lcdBg);
    slIndexA_.setColour(juce::Slider::textBoxTextColourId, ui::Palette::amberBright);
    slIndexA_.setTooltip("Osc A Index (0-127): initial grain position mapped across full Graintable");
    addAndMakeVisible(slIndexA_);
    attIndexA_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts_, params::oscAIndex, slIndexA_);

    kMotionA_ = makeKnob(params::oscAMotion, "MOTION", "Osc A Motion: table traversal speed (leftmost = static)");
    kShiftA_  = makeKnob(params::oscAShift, "SHIFT", "Osc A Shift: formant/harmonic timbre resampling", true);
    kOctA_    = makeKnob(params::oscAOct, "OCT", "Osc A Octave (-4 to +4)", true);
    kSemiA_   = makeKnob(params::oscASemi, "SEMI", "Osc A Semitones (0 to +12)");
    kCentA_   = makeKnob(params::oscACent, "CENT", "Osc A Fine Tune (-50 to +50 cents)", true);
    kVolA_    = makeKnob(params::oscAVol, "VOL", "Osc A Output Level");
    slAtkA_   = makeVSlider(params::oscAAttack, "A", "Osc A Amp Attack");
    slDecA_   = makeVSlider(params::oscADecay, "D", "Osc A Amp Decay");
    slSusA_   = makeVSlider(params::oscASustain, "S", "Osc A Amp Sustain");
    slRelA_   = makeVSlider(params::oscARelease, "R", "Osc A Amp Release");

    // Osc B
    btnOscBOn_.setTooltip("Enable/Disable Oscillator B");
    addAndMakeVisible(btnOscBOn_);
    attOscBOn_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::oscBOn, btnOscBOn_);
    addAndMakeVisible(dispOscB_);
    slIndexB_.setSliderStyle(juce::Slider::LinearHorizontal);
    slIndexB_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 38, 16);
    slIndexB_.setColour(juce::Slider::textBoxBackgroundColourId, ui::Palette::lcdBg);
    slIndexB_.setColour(juce::Slider::textBoxTextColourId, ui::Palette::amberBright);
    slIndexB_.setTooltip("Osc B Index (0-127): initial grain position mapped across full Graintable");
    addAndMakeVisible(slIndexB_);
    attIndexB_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts_, params::oscBIndex, slIndexB_);

    kMotionB_ = makeKnob(params::oscBMotion, "MOTION", "Osc B Motion: table traversal speed (leftmost = static)");
    kShiftB_  = makeKnob(params::oscBShift, "SHIFT", "Osc B Shift: formant/harmonic timbre resampling", true);
    kOctB_    = makeKnob(params::oscBOct, "OCT", "Osc B Octave (-4 to +4)", true);
    kSemiB_   = makeKnob(params::oscBSemi, "SEMI", "Osc B Semitones (0 to +12)");
    kCentB_   = makeKnob(params::oscBCent, "CENT", "Osc B Fine Tune (-50 to +50 cents)", true);
    kVolB_    = makeKnob(params::oscBVol, "VOL", "Osc B Output Level");
    slAtkB_   = makeVSlider(params::oscBAttack, "A", "Osc B Amp Attack");
    slDecB_   = makeVSlider(params::oscBDecay, "D", "Osc B Amp Decay");
    slSusB_   = makeVSlider(params::oscBSustain, "S", "Osc B Amp Sustain");
    slRelB_   = makeVSlider(params::oscBRelease, "R", "Osc B Amp Release");

    // Mod A
    btnModAOn_.setTooltip("Enable/Disable Modulator A");
    btnModASync_.setTooltip("Synchronize Mod A to host DAW tempo (16 divisions)");
    btnModAOneShot_.setTooltip("One Shot: Mod A plays once per note like an envelope");
    for (auto* b : { &btnModAOn_, &btnModASync_, &btnModAOneShot_ })
        addAndMakeVisible(b);
    attModAOn_      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modAOn, btnModAOn_);
    attModASync_    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modASync, btnModASync_);
    attModAOneShot_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modAOneShot, btnModAOneShot_);
    addAndMakeVisible(dispModA_);
    addAndMakeVisible(swModATarget_);

    kModARate_  = makeKnob(params::modARate, "RATE", "Mod A Rate (Hz free, or beat division when Sync is on)");
    kModAPitch_ = makeKnob(params::modAPitch, "PITCH", "Mod A -> Oscillator Pitch (bipolar)", true);
    kModAIndex_ = makeKnob(params::modAIndex, "INDEX", "Mod A -> Graintable Index (bipolar)", true);
    kModAShift_ = makeKnob(params::modAShift, "SHIFT", "Mod A -> Graintable Shift (bipolar)", true);

    // Dynamic Rate tooltip showing exact Sync division or Hz!
    kModARate_->getSlider().textFromValueFunction = [this](double v)
    {
        if (apvts_.getRawParameterValue(params::modASync)->load() >= 0.5f)
            return juce::String(dsp::Modulator::getSyncDivisionName(dsp::Modulator::rateNormToSyncIndex(static_cast<float>(v))));
        return juce::String(dsp::Modulator::rateNormToHz(static_cast<float>(v)), 2) + " Hz";
    };

    // Mod B
    btnModBOn_.setTooltip("Enable/Disable Modulator B");
    btnModBSync_.setTooltip("Synchronize Mod B to host DAW tempo (16 divisions)");
    btnModBOneShot_.setTooltip("One Shot: Mod B plays once per note like an envelope");
    for (auto* b : { &btnModBOn_, &btnModBSync_, &btnModBOneShot_ })
        addAndMakeVisible(b);
    attModBOn_      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modBOn, btnModBOn_);
    attModBSync_    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modBSync, btnModBSync_);
    attModBOneShot_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::modBOneShot, btnModBOneShot_);
    addAndMakeVisible(dispModB_);
    addAndMakeVisible(swModBTarget_);

    kModBRate_   = makeKnob(params::modBRate, "RATE", "Mod B Rate (Hz free, or beat division when Sync is on)");
    kModBMotion_ = makeKnob(params::modBMotion, "MOTION", "Mod B -> Graintable Motion Speed (bipolar)", true);
    kModBVol_    = makeKnob(params::modBVol, "VOL", "Mod B -> Oscillator Volume (bipolar)", true);
    kModBFilter_ = makeKnob(params::modBFilter, "FILTER", "Mod B -> Filter Cutoff Frequency (bipolar)", true);
    kModBModA_   = makeKnob(params::modBModA, "MOD:A", "Mod B -> Mod A Total Amount (bipolar)", true);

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
    kShaperAmt_ = makeKnob(params::shaperAmt, "AMT", "Waveshaper Intensity");
    addAndMakeVisible(routingPanel_);

    // Filter A & Filter B & Filter Env
    btnFltAOn_.setTooltip("Enable/Disable Filter A");
    btnFltAKbd_.setTooltip("Filter A Keyboard Tracking");
    btnFltAEnv_.setTooltip("Enable Filter Envelope modulation for Filter A");
    btnFltBOn_.setTooltip("Enable/Disable Filter B");
    btnFltBKbd_.setTooltip("Filter B Keyboard Tracking");
    btnFltBEnv_.setTooltip("Enable Filter Envelope modulation for Filter B");
    for (auto* b : { &btnFltAOn_, &btnFltAKbd_, &btnFltAEnv_, &btnFltBOn_, &btnFltBKbd_, &btnFltBEnv_ })
        addAndMakeVisible(b);

    attFltAOn_  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltAOn, btnFltAOn_);
    attFltAKbd_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltAKbd, btnFltAKbd_);
    attFltAEnv_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltAEnv, btnFltAEnv_);
    attFltBOn_  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltBOn, btnFltBOn_);
    attFltBKbd_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltBKbd, btnFltBKbd_);
    attFltBEnv_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fltBEnv, btnFltBEnv_);

    addAndMakeVisible(fltAModeLED_);
    addAndMakeVisible(fltBModeLED_);
    kFltAFreq_ = makeKnob(params::fltAFreq, "FREQ", "Filter A Cutoff / AM Carrier Frequency (20 Hz - 20 kHz)");
    kFltARes_  = makeKnob(params::fltARes, "RES", "Filter A Resonance / Comb Feedback / AM Mix");
    kFltBFreq_ = makeKnob(params::fltBFreq, "FREQ", "Filter B Cutoff / AM Carrier Frequency (20 Hz - 20 kHz)");
    kFltBRes_  = makeKnob(params::fltBRes, "RES", "Filter B Resonance / Comb Feedback / AM Mix");

    slFEnvAtk_ = makeVSlider(params::fenvAttack, "A", "Filter Envelope Attack");
    slFEnvDec_ = makeVSlider(params::fenvDecay, "D", "Filter Envelope Decay");
    slFEnvSus_ = makeVSlider(params::fenvSustain, "S", "Filter Envelope Sustain");
    slFEnvRel_ = makeVSlider(params::fenvRelease, "R", "Filter Envelope Release");
    btnFEnvInv_.setTooltip("Invert Filter Envelope polarity");
    addAndMakeVisible(btnFEnvInv_);
    attFEnvInv_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts_, params::fenvInvert, btnFEnvInv_);
    kFEnvAmt_   = makeKnob(params::fenvAmount, "AMT", "Filter Envelope Depth");

    // Output
    kMasterVol_    = makeKnob(params::masterVol, "VOL", "Master Output Volume");
    kMasterSpread_ = makeKnob(params::masterSpread, "SPREAD", "Stereo Spread between Channel A (L) and Channel B (R)");

    // Interactive On-Screen & QWERTY Keyboard
    for (auto* btn : { &octDownBtn_, &octUpBtn_ })
    {
        btn->setColour(juce::TextButton::buttonColourId, ui::Palette::panelDark);
        btn->setColour(juce::TextButton::textColourOffId, ui::Palette::amberBright);
        btn->setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
    }
    octDownBtn_.setTooltip("Lower QWERTY keyboard octave (Z)");
    octUpBtn_.setTooltip("Raise QWERTY keyboard octave (X)");
    octDownBtn_.onClick = [this]() { shiftQwertyOctave(-1); };
    octUpBtn_.onClick = [this]() { shiftQwertyOctave(+1); };

    keyboardComp_.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, ui::Palette::labelLight.darker(0.08f));
    keyboardComp_.setColour(juce::MidiKeyboardComponent::blackNoteColourId, ui::Palette::rackChassis);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, ui::Palette::borderDark);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, ui::Palette::amberGlow.withAlpha(0.45f));
    keyboardComp_.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, ui::Palette::amberBright);
    keyboardComp_.setColour(juce::MidiKeyboardComponent::textLabelColourId, ui::Palette::panelDark);
    keyboardComp_.setAvailableRange(24, 108);
    keyboardComp_.setKeyWidth(19.5f);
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
        pwr->getProperties().set("powerLed", true);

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
    auto area = bounds.reduced(8, 22);

    // Top row: Polyphony LCD spinner, Porta knob, Legato toggle
    auto topRow = area.removeFromTop(62);
    spinPoly_->setBounds(topRow.removeFromLeft(72).reduced(2, 4));
    kPorta_->setBounds(topRow.removeFromLeft(64));
    btnLegato_.setBounds(topRow.reduced(2).withSizeKeepingCentre(66, 24));

    area.removeFromTop(6);

    // Wheels row: Pitch Bend, Mod Wheel, PB Range LCD spinner
    auto wheelRow = area.removeFromTop(128);
    auto pbCol = wheelRow.removeFromLeft(56);
    pbCol.removeFromBottom(14);
    pitchWheel_.setBounds(pbCol.reduced(7, 2));

    auto mwCol = wheelRow.removeFromLeft(56);
    mwCol.removeFromBottom(14);
    modWheel_.setBounds(mwCol.reduced(7, 2));

    auto rangeCol = wheelRow.reduced(4);
    spinPBRange_->setBounds(rangeCol.withSizeKeepingCentre(74, 54));

    area.removeFromTop(6);

    // Velocity Matrix
    rectVelBox_ = area.removeFromTop(184);
    auto velZone = rectVelBox_.reduced(6, 4);
    velZone.removeFromTop(18); // VELOCITY header
    auto velRow1 = velZone.removeFromTop(72);
    kVelLvlA_->setBounds(velRow1.removeFromLeft(62));
    kVelLvlB_->setBounds(velRow1.removeFromLeft(62));
    kVelFEnv_->setBounds(velRow1);

    auto velRow2 = velZone.removeFromTop(72);
    kVelAtk_->setBounds(velRow2.removeFromLeft(48));
    kVelShift_->setBounds(velRow2.removeFromLeft(48));
    kVelMod_->setBounds(velRow2.removeFromLeft(48));
    swVelTarget_.setBounds(velRow2.reduced(2, 8));

    area.removeFromTop(6);

    // Mod Wheel Matrix
    rectMWBox_ = area;
    auto mwZone = rectMWBox_.reduced(6, 4);
    mwZone.removeFromTop(18); // MOD WHEEL header
    auto mwRow1 = mwZone.removeFromTop(74);
    const int mkW = mwRow1.getWidth() / 4;
    kMWIndex_->setBounds(mwRow1.removeFromLeft(mkW));
    kMWShift_->setBounds(mwRow1.removeFromLeft(mkW));
    kMWFilter_->setBounds(mwRow1.removeFromLeft(mkW));
    kMWMod_->setBounds(mwRow1);

    auto mwRow2 = mwZone;
    swMWTarget_.setBounds(mwRow2.withSizeKeepingCentre(64, 48));
}

void GraintableSynthEditor::ContentRoot::layoutOscillatorSection(juce::Rectangle<int> bounds, bool isOscB)
{
    if (isOscB) rectOscB_ = bounds;
    else        rectOscA_ = bounds;

    auto area = bounds.reduced(8, 22);
    auto& btnOn = isOscB ? btnOscBOn_ : btnOscAOn_;
    auto& disp = isOscB ? dispOscB_ : dispOscA_;
    auto& slIdx = isOscB ? slIndexB_ : slIndexA_;
    auto& kMot = isOscB ? kMotionB_ : kMotionA_;
    auto& kShf = isOscB ? kShiftB_ : kShiftA_;
    auto& kOct = isOscB ? kOctB_ : kOctA_;
    auto& kSem = isOscB ? kSemiB_ : kSemiA_;
    auto& kCnt = isOscB ? kCentB_ : kCentA_;
    auto& kVol = isOscB ? kVolB_ : kVolA_;
    auto& sA = isOscB ? slAtkB_ : slAtkA_;
    auto& sD = isOscB ? slDecB_ : slDecA_;
    auto& sS = isOscB ? slSusB_ : slSusA_;
    auto& sR = isOscB ? slRelB_ : slRelA_;

    // Right side: Vol + ADSR faders
    auto rightEnv = area.removeFromRight(182);
    kVol->setBounds(rightEnv.removeFromLeft(56).withSizeKeepingCentre(54, 72));
    const int faderW = rightEnv.getWidth() / 4;
    sA->setBounds(rightEnv.removeFromLeft(faderW).reduced(2, 2));
    sD->setBounds(rightEnv.removeFromLeft(faderW).reduced(2, 2));
    sS->setBounds(rightEnv.removeFromLeft(faderW).reduced(2, 2));
    sR->setBounds(rightEnv.reduced(2, 2));

    area.removeFromRight(6);

    // Top bar: Red LED Power + Wide Graintable LCD Display
    auto topBar = area.removeFromTop(48);
    btnOn.setBounds(topBar.removeFromLeft(66).reduced(1, 10));
    topBar.removeFromLeft(4);
    disp.setBounds(topBar);

    area.removeFromTop(6);

    // Index slider row
    auto idxRow = area.removeFromTop(26);
    idxRow.removeFromLeft(44); // space for "INDEX" label
    slIdx.setBounds(idxRow);

    area.removeFromTop(6);

    // Knobs row: Motion, Shift, Octave, Semi, Cent
    auto knobRow = area;
    const int kw = knobRow.getWidth() / 5;
    kMot->setBounds(knobRow.removeFromLeft(kw));
    kShf->setBounds(knobRow.removeFromLeft(kw));
    kOct->setBounds(knobRow.removeFromLeft(kw));
    kSem->setBounds(knobRow.removeFromLeft(kw));
    kCnt->setBounds(knobRow);
}

void GraintableSynthEditor::ContentRoot::layoutModulatorSection(juce::Rectangle<int> bounds, bool isModB)
{
    if (isModB) rectModB_ = bounds;
    else        rectModA_ = bounds;

    auto area = bounds.reduced(8, 22);
    auto& btnOn = isModB ? btnModBOn_ : btnModAOn_;
    auto& btnSync = isModB ? btnModBSync_ : btnModASync_;
    auto& btnOS = isModB ? btnModBOneShot_ : btnModAOneShot_;
    auto& disp = isModB ? dispModB_ : dispModA_;
    auto& swTgt = isModB ? swModBTarget_ : swModATarget_;
    auto& kRate = isModB ? kModBRate_ : kModARate_;

    auto leftCol = area.removeFromLeft(182);
    auto btnRow = leftCol.removeFromTop(24);
    btnOn.setBounds(btnRow.removeFromLeft(66).reduced(1));
    btnSync.setBounds(btnRow.removeFromLeft(50).reduced(1));
    btnOS.setBounds(btnRow.reduced(1)); // 64px wide -> "1-SHOT" renders completely!

    leftCol.removeFromTop(4);
    disp.setBounds(leftCol);

    area.removeFromLeft(6);
    kRate->setBounds(area.removeFromLeft(52).withSizeKeepingCentre(50, 72));
    swTgt.setBounds(area.removeFromLeft(36).withSizeKeepingCentre(34, 58));
    area.removeFromLeft(4);

    if (!isModB)
    {
        const int kw = area.getWidth() / 3;
        kModAPitch_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(56, 72));
        kModAIndex_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(56, 72));
        kModAShift_->setBounds(area.withSizeKeepingCentre(56, 72));
    }
    else
    {
        const int kw = area.getWidth() / 4;
        kModBMotion_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(46, 72));
        kModBVol_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(46, 72));
        kModBFilter_->setBounds(area.removeFromLeft(kw).withSizeKeepingCentre(46, 72));
        kModBModA_->setBounds(area.withSizeKeepingCentre(46, 72));
    }
}

void GraintableSynthEditor::ContentRoot::layoutBottomSection(juce::Rectangle<int> bounds)
{
    // Shaper (152), Filter A (212), Filter Env (184), Filter B (212), Output (140) = 924 with 6px gaps
    rectShaper_ = bounds.removeFromLeft(152);
    bounds.removeFromLeft(6);
    rectFltA_   = bounds.removeFromLeft(212);
    bounds.removeFromLeft(6);
    rectFEnv_   = bounds.removeFromLeft(184);
    bounds.removeFromLeft(6);
    rectFltB_   = bounds.removeFromLeft(212);
    bounds.removeFromLeft(6);
    rectOut_    = bounds;

    // Shaper
    {
        auto a = rectShaper_.reduced(8, 22);
        btnShaperOn_.setBounds(a.removeFromTop(24).removeFromLeft(62));
        a.removeFromTop(6);
        shaperModeLED_.setBounds(a.removeFromLeft(78));
        a.removeFromLeft(4);
        kShaperAmt_->setBounds(a.withSizeKeepingCentre(54, 72));
    }

    // Filter A & Filter B helper
    auto layoutFlt = [](juce::Rectangle<int> r,
                        juce::ToggleButton& on, juce::ToggleButton& kbd, juce::ToggleButton& env,
                        ui::ModeSelectorLEDGroup& modes, ui::LabeledKnob& freq, ui::LabeledKnob& res)
    {
        auto a = r.reduced(8, 22);
        auto top = a.removeFromTop(24);
        on.setBounds(top.removeFromLeft(56).reduced(1));
        kbd.setBounds(top.removeFromLeft(62).reduced(1));
        env.setBounds(top.reduced(1));
        a.removeFromTop(6);
        modes.setBounds(a.removeFromLeft(88));
        a.removeFromLeft(6);
        auto knobs = a;
        auto topK = knobs.removeFromTop(knobs.getHeight() / 2);
        freq.setBounds(topK.withSizeKeepingCentre(68, 72));
        res.setBounds(knobs.withSizeKeepingCentre(68, 72));
    };

    layoutFlt(rectFltA_, btnFltAOn_, btnFltAKbd_, btnFltAEnv_, fltAModeLED_, *kFltAFreq_, *kFltARes_);
    layoutFlt(rectFltB_, btnFltBOn_, btnFltBKbd_, btnFltBEnv_, fltBModeLED_, *kFltBFreq_, *kFltBRes_);

    // Filter Env
    {
        auto a = rectFEnv_.reduced(8, 24);
        auto faders = a.removeFromTop(126);
        const int fw = faders.getWidth() / 4;
        slFEnvAtk_->setBounds(faders.removeFromLeft(fw).reduced(2));
        slFEnvDec_->setBounds(faders.removeFromLeft(fw).reduced(2));
        slFEnvSus_->setBounds(faders.removeFromLeft(fw).reduced(2));
        slFEnvRel_->setBounds(faders.reduced(2));
        a.removeFromTop(6);
        btnFEnvInv_.setBounds(a.removeFromLeft(64).withSizeKeepingCentre(56, 24));
        kFEnvAmt_->setBounds(a.withSizeKeepingCentre(62, 66));
    }

    // Output (140px wide - full title + Vol + Spread)
    {
        auto a = rectOut_.reduced(8, 24);
        kMasterVol_->setBounds(a.removeFromTop(a.getHeight() / 2).withSizeKeepingCentre(68, 76));
        kMasterSpread_->setBounds(a.withSizeKeepingCentre(68, 76));
    }
}

void GraintableSynthEditor::ContentRoot::resized()
{
    auto area = getLocalBounds();
    presetBar_.setBounds(area.removeFromTop(36));

    // Rack ears left & right (14px each side)
    area.removeFromLeft(14);
    area.removeFromRight(14);

    // Bottom interactive piano & PC keyboard strip
    auto keysStrip = area.removeFromBottom(64).reduced(8, 4);
    rectKeys_ = keysStrip;
    auto octPanel = keysStrip.removeFromLeft(138).reduced(4, 4);
    auto octBtns = octPanel.removeFromBottom(22);
    octDownBtn_.setBounds(octBtns.removeFromLeft(octBtns.getWidth() / 2).reduced(1));
    octUpBtn_.setBounds(octBtns.reduced(1));
    keyboardComp_.setBounds(keysStrip.reduced(2, 3));

    auto body = area.reduced(8, 6);
    auto playCol = body.removeFromLeft(224);
    layoutPlayColumn(playCol);

    body.removeFromLeft(8);

    auto oscRow = body.removeFromTop(204);
    const int oscW = (oscRow.getWidth() - 8) / 2;
    layoutOscillatorSection(oscRow.removeFromLeft(oscW), false);
    oscRow.removeFromLeft(8);
    layoutOscillatorSection(oscRow, true);

    body.removeFromTop(6);

    auto modRow = body.removeFromTop(134);
    const int modW = (modRow.getWidth() - 8) / 2;
    layoutModulatorSection(modRow.removeFromLeft(modW), false);
    modRow.removeFromLeft(8);
    layoutModulatorSection(modRow, true);

    body.removeFromTop(6);

    // Horizontal Signal Routing Strip bridging Osc/Mod -> Shaper/Filter A/Filter B
    rectRoute_ = body.removeFromTop(44);
    routingPanel_.setBounds(rectRoute_);

    body.removeFromTop(6);
    layoutBottomSection(body);
}

void GraintableSynthEditor::ContentRoot::paint(juce::Graphics& g)
{
    const auto full = getLocalBounds().toFloat();
    g.setColour(ui::Palette::rackChassis);
    g.fillRect(full);

    // Metallic rack ears on left & right (14px wide)
    const auto earLeft  = juce::Rectangle<float>(0.0f, 36.0f, 14.0f, full.getHeight() - 36.0f);
    const auto earRight = juce::Rectangle<float>(full.getWidth() - 14.0f, 36.0f, 14.0f, full.getHeight() - 36.0f);
    g.setColour(ui::Palette::rackEar);
    g.fillRect(earLeft);
    g.fillRect(earRight);

    // Steel-slate metallic faceplate between rack ears
    const auto plate = juce::Rectangle<float>(14.0f, 36.0f, full.getWidth() - 28.0f, full.getHeight() - 36.0f);
    juce::ColourGradient faceGrad(ui::Palette::faceplateTop, 0.0f, 36.0f,
                                  ui::Palette::faceplateBottom, 0.0f, plate.getBottom(), false);
    g.setGradientFill(faceGrad);
    g.fillRect(plate);

    g.setColour(ui::Palette::borderDark);
    g.drawVerticalLine(14, 36.0f, full.getHeight());
    g.drawVerticalLine(static_cast<int>(full.getWidth() - 14.0f), 36.0f, full.getHeight());

    // Rack mounting screws on ears
    auto drawScrew = [&](float cx, float cy)
    {
        g.setColour(ui::Palette::panelDark);
        g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
        g.setColour(ui::Palette::borderLight);
        g.drawEllipse(cx - 4.5f, cy - 4.5f, 9.0f, 9.0f, 0.9f);
        g.drawLine(cx - 3.0f, cy - 2.0f, cx + 3.0f, cy + 2.0f, 1.3f);
    };
    drawScrew(7.0f, 52.0f);
    drawScrew(full.getWidth() - 7.0f, 52.0f);
    drawScrew(7.0f, full.getHeight() - 18.0f);
    drawScrew(full.getWidth() - 7.0f, full.getHeight() - 18.0f);

    auto drawModulePanel = [&](juce::Rectangle<int> r, const juce::String& title = {}, bool amberTitle = false)
    {
        const auto rf = r.toFloat();
        g.setColour(ui::Palette::panelMid);
        g.fillRoundedRectangle(rf, 4.0f);
        g.setColour(ui::Palette::borderDark);
        g.drawRoundedRectangle(rf, 4.0f, 1.2f);
        g.setColour(ui::Palette::borderLight.withAlpha(0.25f));
        g.drawHorizontalLine(r.getY() + 1, rf.getX() + 3.0f, rf.getRight() - 3.0f);

        if (title.isNotEmpty())
        {
            g.setColour(ui::Palette::panelDark);
            g.fillRoundedRectangle(rf.withHeight(18.0f), 3.0f);
            g.setColour(amberTitle ? ui::Palette::amberBright : ui::Palette::labelLight);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(title, r.withHeight(18).reduced(8, 0), juce::Justification::centredLeft);
        }
    };

    drawModulePanel(rectPlay_, "PLAY / MIDI");
    drawModulePanel(rectOscA_, "osc : A", true);
    drawModulePanel(rectOscB_, "osc : B", true);
    drawModulePanel(rectModA_, "mod : A", true);
    drawModulePanel(rectModB_, "mod : B", true);
    drawModulePanel(rectShaper_, "SHAPER");
    drawModulePanel(rectFltA_, "FILTER A");
    drawModulePanel(rectFEnv_, "FILTER ENV");
    drawModulePanel(rectFltB_, "FILTER B");
    drawModulePanel(rectOut_, "OUTPUT");
    drawModulePanel(rectKeys_);

    // Sub-chassis frames inside Play column for Velocity & Mod Wheel
    auto drawSubBox = [&](juce::Rectangle<int> r, const juce::String& label)
    {
        const auto rf = r.toFloat();
        g.setColour(ui::Palette::panelInset);
        g.fillRoundedRectangle(rf, 3.0f);
        g.setColour(ui::Palette::borderDark);
        g.drawRoundedRectangle(rf, 3.0f, 1.0f);
        g.setColour(ui::Palette::amberBright);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(label, r.withHeight(16).reduced(6, 1), juce::Justification::centredLeft);
    };
    drawSubBox(rectVelBox_, "VELOCITY");
    drawSubBox(rectMWBox_, "MOD WHEEL");

    // Keyboard octave & QWERTY hint readout
    const auto octLcd = juce::Rectangle<int>(rectKeys_.getX() + 6, rectKeys_.getY() + 4, 128, 24);
    g.setColour(ui::Palette::lcdBg);
    g.fillRoundedRectangle(octLcd.toFloat(), 3.0f);
    g.setColour(ui::Palette::amberBright);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("KEYS: A-K | OCT C" + juce::String(qwertyOctave_), octLcd.reduced(4, 0), juce::Justification::centred);

    // Inline labels for Index sliders & Play wheels
    g.setColour(ui::Palette::labelLight);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("INDEX", rectOscA_.getX() + 10, rectOscA_.getY() + 78, 42, 22, juce::Justification::centredLeft);
    g.drawText("INDEX", rectOscB_.getX() + 10, rectOscB_.getY() + 78, 42, 22, juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("PB",  rectPlay_.getX() + 8,  rectPlay_.getY() + 202, 56, 14, juce::Justification::centred);
    g.drawText("MOD", rectPlay_.getX() + 64, rectPlay_.getY() + 202, 56, 14, juce::Justification::centred);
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
    constrainer_.setSizeLimits(900, 555, 1800, 1110);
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
