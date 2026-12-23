#include "PluginProcessor/GraintableSynthProcessor.h"
#include "PluginEditor/GraintableSynthEditor.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace graintable
{

GraintableSynthProcessor::GraintableSynthProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMETERS", params::createParameterLayout(voiceManager_.getLibrary())),
      presetManager_(apvts_)
{
    auto bind = [this](const char* id) -> std::atomic<float>*
    {
        return apvts_.getRawParameterValue(id);
    };

    pOscAOn_      = bind(params::oscAOn);
    pOscATable_   = bind(params::oscATable);
    pOscAIndex_   = bind(params::oscAIndex);
    pOscAMotion_  = bind(params::oscAMotion);
    pOscAShift_   = bind(params::oscAShift);
    pOscAOct_     = bind(params::oscAOct);
    pOscASemi_    = bind(params::oscASemi);
    pOscACent_    = bind(params::oscACent);
    pOscAVol_     = bind(params::oscAVol);
    pOscAAtk_     = bind(params::oscAAttack);
    pOscADec_     = bind(params::oscADecay);
    pOscASus_     = bind(params::oscASustain);
    pOscARel_     = bind(params::oscARelease);

    pOscBOn_      = bind(params::oscBOn);
    pOscBTable_   = bind(params::oscBTable);
    pOscBIndex_   = bind(params::oscBIndex);
    pOscBMotion_  = bind(params::oscBMotion);
    pOscBShift_   = bind(params::oscBShift);
    pOscBOct_     = bind(params::oscBOct);
    pOscBSemi_    = bind(params::oscBSemi);
    pOscBCent_    = bind(params::oscBCent);
    pOscBVol_     = bind(params::oscBVol);
    pOscBAtk_     = bind(params::oscBAttack);
    pOscBDec_     = bind(params::oscBDecay);
    pOscBSus_     = bind(params::oscBSustain);
    pOscBRel_     = bind(params::oscBRelease);

    pModAOn_      = bind(params::modAOn);
    pModACurve_   = bind(params::modACurve);
    pModARate_    = bind(params::modARate);
    pModASync_    = bind(params::modASync);
    pModAOneShot_ = bind(params::modAOneShot);
    pModATarget_  = bind(params::modATarget);
    pModAPitch_   = bind(params::modAPitch);
    pModAIndex_   = bind(params::modAIndex);
    pModAShift_   = bind(params::modAShift);

    pModBOn_      = bind(params::modBOn);
    pModBCurve_   = bind(params::modBCurve);
    pModBRate_    = bind(params::modBRate);
    pModBSync_    = bind(params::modBSync);
    pModBOneShot_ = bind(params::modBOneShot);
    pModBTarget_  = bind(params::modBTarget);
    pModBMotion_  = bind(params::modBMotion);
    pModBVol_     = bind(params::modBVol);
    pModBFilter_  = bind(params::modBFilter);
    pModBModA_    = bind(params::modBModA);

    pFltAOn_      = bind(params::fltAOn);
    pFltAMode_    = bind(params::fltAMode);
    pFltAKbd_     = bind(params::fltAKbd);
    pFltAEnv_     = bind(params::fltAEnv);
    pFltAFreq_    = bind(params::fltAFreq);
    pFltARes_     = bind(params::fltARes);

    pFltBOn_      = bind(params::fltBOn);
    pFltBMode_    = bind(params::fltBMode);
    pFltBKbd_     = bind(params::fltBKbd);
    pFltBEnv_     = bind(params::fltBEnv);
    pFltBFreq_    = bind(params::fltBFreq);
    pFltBRes_     = bind(params::fltBRes);

    pFEnvAtk_     = bind(params::fenvAttack);
    pFEnvDec_     = bind(params::fenvDecay);
    pFEnvSus_     = bind(params::fenvSustain);
    pFEnvRel_     = bind(params::fenvRelease);
    pFEnvInv_     = bind(params::fenvInvert);
    pFEnvAmt_     = bind(params::fenvAmount);

    pShaperOn_    = bind(params::shaperOn);
    pShaperMode_  = bind(params::shaperMode);
    pShaperAmt_   = bind(params::shaperAmt);

    pRouteOscAToA_ = bind(params::routeOscAToA);
    pRouteOscAToB_ = bind(params::routeOscAToB);
    pRouteOscBToA_ = bind(params::routeOscBToA);
    pRouteOscBToB_ = bind(params::routeOscBToB);
    pRouteFltBToA_ = bind(params::routeFilterBToA);

    pVelLvlA_     = bind(params::velLvlA);
    pVelLvlB_     = bind(params::velLvlB);
    pVelFEnv_     = bind(params::velFEnv);
    pVelAtk_      = bind(params::velAtk);
    pVelShift_    = bind(params::velShift);
    pVelMod_      = bind(params::velMod);
    pVelTarget_   = bind(params::velTarget);

    pMWIndex_     = bind(params::mwIndex);
    pMWShift_     = bind(params::mwShift);
    pMWFilter_    = bind(params::mwFilter);
    pMWMod_       = bind(params::mwMod);
    pMWTarget_    = bind(params::mwTarget);

    pPolyphony_    = bind(params::playPolyphony);
    pPorta_        = bind(params::playPorta);
    pLegato_       = bind(params::playLegato);
    pPBRange_      = bind(params::playPBRange);
    pMasterVol_    = bind(params::masterVol);
    pMasterSpread_ = bind(params::masterSpread);
}

void GraintableSynthProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    voiceManager_.prepare(sampleRate);

    constexpr double smoothTimeSec = 0.015;
    smoothIndexA_.reset(sampleRate, smoothTimeSec);
    smoothMotionA_.reset(sampleRate, smoothTimeSec);
    smoothShiftA_.reset(sampleRate, smoothTimeSec);
    smoothVolA_.reset(sampleRate, smoothTimeSec);

    smoothIndexB_.reset(sampleRate, smoothTimeSec);
    smoothMotionB_.reset(sampleRate, smoothTimeSec);
    smoothShiftB_.reset(sampleRate, smoothTimeSec);
    smoothVolB_.reset(sampleRate, smoothTimeSec);

    smoothFltAFreq_.reset(sampleRate, smoothTimeSec);
    smoothFltARes_.reset(sampleRate, smoothTimeSec);
    smoothFltBFreq_.reset(sampleRate, smoothTimeSec);
    smoothFltBRes_.reset(sampleRate, smoothTimeSec);

    smoothShaperAmt_.reset(sampleRate, smoothTimeSec);
    smoothMasterVol_.reset(sampleRate, smoothTimeSec);
    smoothSpread_.reset(sampleRate, smoothTimeSec);

    smoothIndexA_.setCurrentAndTargetValue(pOscAIndex_->load());
    smoothMotionA_.setCurrentAndTargetValue(pOscAMotion_->load());
    smoothShiftA_.setCurrentAndTargetValue(pOscAShift_->load());
    smoothVolA_.setCurrentAndTargetValue(pOscAVol_->load());

    smoothIndexB_.setCurrentAndTargetValue(pOscBIndex_->load());
    smoothMotionB_.setCurrentAndTargetValue(pOscBMotion_->load());
    smoothShiftB_.setCurrentAndTargetValue(pOscBShift_->load());
    smoothVolB_.setCurrentAndTargetValue(pOscBVol_->load());

    smoothFltAFreq_.setCurrentAndTargetValue(pFltAFreq_->load());
    smoothFltARes_.setCurrentAndTargetValue(pFltARes_->load());
    smoothFltBFreq_.setCurrentAndTargetValue(pFltBFreq_->load());
    smoothFltBRes_.setCurrentAndTargetValue(pFltBRes_->load());

    smoothShaperAmt_.setCurrentAndTargetValue(pShaperAmt_->load());
    smoothMasterVol_.setCurrentAndTargetValue(pMasterVol_->load());
    smoothSpread_.setCurrentAndTargetValue(pMasterSpread_->load());
}

void GraintableSynthProcessor::releaseResources()
{
    voiceManager_.reset();
    keyboardState_.reset();
}

bool GraintableSynthProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

dsp::HostTempoInfo GraintableSynthProcessor::queryHostTempoInfo() const noexcept
{
    dsp::HostTempoInfo info = fallbackTempo_;
    if (const auto* ph = getPlayHead())
    {
        if (const auto pos = ph->getPosition())
        {
            if (const auto bpm = pos->getBpm())
                info.bpm = *bpm;
            if (const auto ppq = pos->getPpqPosition())
                info.ppqPosition = *ppq;
            info.isPlaying = pos->getIsPlaying();
        }
    }
    return info;
}

dsp::SynthEngineParams GraintableSynthProcessor::readParamsSnapshot() const noexcept
{
    dsp::SynthEngineParams p;

    p.oscA.enabled        = (pOscAOn_->load() >= 0.5f);
    p.tableIndexA         = static_cast<int>(std::lround(pOscATable_->load()));
    p.oscA.index0to127    = pOscAIndex_->load();
    p.oscA.motion0to1     = pOscAMotion_->load();
    p.oscA.shiftMinus1to1 = pOscAShift_->load();
    p.oscA.octave         = static_cast<int>(std::lround(pOscAOct_->load()));
    p.oscA.semi           = static_cast<int>(std::lround(pOscASemi_->load()));
    p.oscA.cent           = pOscACent_->load();
    p.oscA.volume         = pOscAVol_->load();
    p.envA.attackSec      = pOscAAtk_->load();
    p.envA.decaySec       = pOscADec_->load();
    p.envA.sustainLevel   = pOscASus_->load();
    p.envA.releaseSec     = pOscARel_->load();

    p.oscB.enabled        = (pOscBOn_->load() >= 0.5f);
    p.tableIndexB         = static_cast<int>(std::lround(pOscBTable_->load()));
    p.oscB.index0to127    = pOscBIndex_->load();
    p.oscB.motion0to1     = pOscBMotion_->load();
    p.oscB.shiftMinus1to1 = pOscBShift_->load();
    p.oscB.octave         = static_cast<int>(std::lround(pOscBOct_->load()));
    p.oscB.semi           = static_cast<int>(std::lround(pOscBSemi_->load()));
    p.oscB.cent           = pOscBCent_->load();
    p.oscB.volume         = pOscBVol_->load();
    p.envB.attackSec      = pOscBAtk_->load();
    p.envB.decaySec       = pOscBDec_->load();
    p.envB.sustainLevel   = pOscBSus_->load();
    p.envB.releaseSec     = pOscBRel_->load();

    p.modA.enabled     = (pModAOn_->load() >= 0.5f);
    p.modA.curve       = static_cast<dsp::ModCurve>(std::clamp(static_cast<int>(std::lround(pModACurve_->load())),
                                                               0, static_cast<int>(dsp::ModCurve::NumCurves) - 1));
    p.modA.rateNorm    = pModARate_->load();
    p.modA.sync        = (pModASync_->load() >= 0.5f);
    p.modA.oneShot     = (pModAOneShot_->load() >= 0.5f);
    p.modA.target      = static_cast<dsp::ModTarget>(std::clamp(static_cast<int>(std::lround(pModATarget_->load())), 0, 2));
    p.modA.pitchAmount = pModAPitch_->load();
    p.modA.indexAmount = pModAIndex_->load();
    p.modA.shiftAmount = pModAShift_->load();

    p.modB.enabled      = (pModBOn_->load() >= 0.5f);
    p.modB.curve        = static_cast<dsp::ModCurve>(std::clamp(static_cast<int>(std::lround(pModBCurve_->load())),
                                                                0, static_cast<int>(dsp::ModCurve::NumCurves) - 1));
    p.modB.rateNorm     = pModBRate_->load();
    p.modB.sync         = (pModBSync_->load() >= 0.5f);
    p.modB.oneShot      = (pModBOneShot_->load() >= 0.5f);
    p.modB.target       = static_cast<dsp::ModTarget>(std::clamp(static_cast<int>(std::lround(pModBTarget_->load())), 0, 2));
    p.modB.motionAmount = pModBMotion_->load();
    p.modB.volAmount    = pModBVol_->load();
    p.modB.filterAmount = pModBFilter_->load();
    p.modB.modAAmount   = pModBModA_->load();

    p.filterA.enabled     = (pFltAOn_->load() >= 0.5f);
    p.filterA.mode        = static_cast<dsp::FilterMode>(std::clamp(static_cast<int>(std::lround(pFltAMode_->load())),
                                                                    0, static_cast<int>(dsp::FilterMode::NumModes) - 1));
    p.filterA.kbdTracking = (pFltAKbd_->load() >= 0.5f);
    p.filterA.envEnabled  = (pFltAEnv_->load() >= 0.5f);
    p.filterA.freqHz      = pFltAFreq_->load();
    p.filterA.resonance   = pFltARes_->load();

    p.filterB.enabled     = (pFltBOn_->load() >= 0.5f);
    p.filterB.mode        = static_cast<dsp::FilterMode>(std::clamp(static_cast<int>(std::lround(pFltBMode_->load())),
                                                                    0, static_cast<int>(dsp::FilterMode::NumModes) - 1));
    p.filterB.kbdTracking = (pFltBKbd_->load() >= 0.5f);
    p.filterB.envEnabled  = (pFltBEnv_->load() >= 0.5f);
    p.filterB.freqHz      = pFltBFreq_->load();
    p.filterB.resonance   = pFltBRes_->load();

    p.filterEnv.attackSec    = pFEnvAtk_->load();
    p.filterEnv.decaySec     = pFEnvDec_->load();
    p.filterEnv.sustainLevel = pFEnvSus_->load();
    p.filterEnv.releaseSec   = pFEnvRel_->load();
    p.filterEnvInvert        = (pFEnvInv_->load() >= 0.5f);
    p.filterEnvAmount        = pFEnvAmt_->load();

    p.shaper.enabled = (pShaperOn_->load() >= 0.5f);
    p.shaper.mode    = static_cast<dsp::ShaperMode>(std::clamp(static_cast<int>(std::lround(pShaperMode_->load())),
                                                               0, static_cast<int>(dsp::ShaperMode::NumModes) - 1));
    p.shaper.amount  = pShaperAmt_->load();

    p.routing.oscAToFilterA    = (pRouteOscAToA_->load() >= 0.5f);
    p.routing.oscAToFilterB    = (pRouteOscAToB_->load() >= 0.5f);
    p.routing.oscBToFilterA    = (pRouteOscBToA_->load() >= 0.5f);
    p.routing.oscBToFilterB    = (pRouteOscBToB_->load() >= 0.5f);
    p.routing.filterBToFilterA = (pRouteFltBToA_->load() >= 0.5f);

    p.velocityMod.levelA    = pVelLvlA_->load();
    p.velocityMod.levelB    = pVelLvlB_->load();
    p.velocityMod.filterEnv = pVelFEnv_->load();
    p.velocityMod.attack    = pVelAtk_->load();
    p.velocityMod.shift     = pVelShift_->load();
    p.velocityMod.mod       = pVelMod_->load();
    p.velocityMod.targetAB  = std::clamp(static_cast<int>(std::lround(pVelTarget_->load())), 0, 2);

    p.modWheelMod.index    = pMWIndex_->load();
    p.modWheelMod.shift    = pMWShift_->load();
    p.modWheelMod.filter   = pMWFilter_->load();
    p.modWheelMod.mod      = pMWMod_->load();
    p.modWheelMod.targetAB = std::clamp(static_cast<int>(std::lround(pMWTarget_->load())), 0, 2);

    p.polyphony          = static_cast<int>(std::lround(pPolyphony_->load()));
    p.portamentoSec      = pPorta_->load();
    p.legato             = (pLegato_->load() >= 0.5f);
    p.pitchBendSemitones = currentPitchBendNorm_.load(std::memory_order_relaxed) * pPBRange_->load();
    p.modWheel           = currentModWheelNorm_.load(std::memory_order_relaxed);

    p.masterVolume = pMasterVol_->load();
    p.stereoSpread = pMasterSpread_->load();

    return p;
}

void GraintableSynthProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    keyboardState_.processNextMidiBuffer(midiMessages, 0, numSamples, true);

    auto params = readParamsSnapshot();
    const auto baseTempo = queryHostTempoInfo();
    const double beatsPerSample = std::clamp(baseTempo.bpm, 20.0, 400.0) / (60.0 * getSampleRate());

    smoothIndexA_.setTargetValue(params.oscA.index0to127);
    smoothMotionA_.setTargetValue(params.oscA.motion0to1);
    smoothShiftA_.setTargetValue(params.oscA.shiftMinus1to1);
    smoothVolA_.setTargetValue(params.oscA.volume);

    smoothIndexB_.setTargetValue(params.oscB.index0to127);
    smoothMotionB_.setTargetValue(params.oscB.motion0to1);
    smoothShiftB_.setTargetValue(params.oscB.shiftMinus1to1);
    smoothVolB_.setTargetValue(params.oscB.volume);

    smoothFltAFreq_.setTargetValue(params.filterA.freqHz);
    smoothFltARes_.setTargetValue(params.filterA.resonance);
    smoothFltBFreq_.setTargetValue(params.filterB.freqHz);
    smoothFltBRes_.setTargetValue(params.filterB.resonance);

    smoothShaperAmt_.setTargetValue(params.shaper.amount);
    smoothMasterVol_.setTargetValue(params.masterVolume);
    smoothSpread_.setTargetValue(params.stereoSpread);

    float* left = buffer.getWritePointer(0);
    float* right = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;
    std::array<float, 32> monoScratchR {};

    auto renderSegment = [&](int startSample, int count)
    {
        int offset = 0;
        while (offset < count)
        {
            const int chunk = std::min(count - offset, 32);

            params.oscA.index0to127    = smoothIndexA_.skip(chunk);
            params.oscA.motion0to1     = smoothMotionA_.skip(chunk);
            params.oscA.shiftMinus1to1 = smoothShiftA_.skip(chunk);
            params.oscA.volume         = smoothVolA_.skip(chunk);

            params.oscB.index0to127    = smoothIndexB_.skip(chunk);
            params.oscB.motion0to1     = smoothMotionB_.skip(chunk);
            params.oscB.shiftMinus1to1 = smoothShiftB_.skip(chunk);
            params.oscB.volume         = smoothVolB_.skip(chunk);

            params.filterA.freqHz    = smoothFltAFreq_.skip(chunk);
            params.filterA.resonance = smoothFltARes_.skip(chunk);
            params.filterB.freqHz    = smoothFltBFreq_.skip(chunk);
            params.filterB.resonance = smoothFltBRes_.skip(chunk);

            params.shaper.amount  = smoothShaperAmt_.skip(chunk);
            params.masterVolume   = smoothMasterVol_.skip(chunk);
            params.stereoSpread   = smoothSpread_.skip(chunk);

            params.pitchBendSemitones = currentPitchBendNorm_.load(std::memory_order_relaxed) * pPBRange_->load();
            params.modWheel = currentModWheelNorm_.load(std::memory_order_relaxed);

            auto segTempo = baseTempo;
            segTempo.ppqPosition += static_cast<double>(startSample + offset) * beatsPerSample;

            float* dstL = left + startSample + offset;
            float* dstR = (right != nullptr) ? (right + startSample + offset) : monoScratchR.data();

            voiceManager_.renderBlock(dstL, dstR, chunk, params, segTempo);

            if (right == nullptr)
            {
                for (int i = 0; i < chunk; ++i)
                    dstL[i] = 0.5f * (dstL[i] + monoScratchR[static_cast<std::size_t>(i)]);
            }

            offset += chunk;
        }
    };

    int sampleCursor = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventSample = std::clamp(metadata.samplePosition, 0, numSamples);
        if (eventSample > sampleCursor)
        {
            renderSegment(sampleCursor, eventSample - sampleCursor);
            sampleCursor = eventSample;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            voiceManager_.noteOn(msg.getNoteNumber(), msg.getFloatVelocity(), params);
            telemetryNoteCounter_.fetch_add(1, std::memory_order_relaxed);
        }
        else if (msg.isNoteOff())
        {
            voiceManager_.noteOff(msg.getNoteNumber(), params);
        }
        else if (msg.isPitchWheel())
        {
            currentPitchBendNorm_.store(static_cast<float>(msg.getPitchWheelValue() - 8192) / 8192.0f,
                                        std::memory_order_relaxed);
        }
        else if (msg.isController())
        {
            if (msg.getControllerNumber() == 1)
                currentModWheelNorm_.store(static_cast<float>(msg.getControllerValue()) / 127.0f,
                                           std::memory_order_relaxed);
            else if (msg.getControllerNumber() == 123 || msg.getControllerNumber() == 120)
                voiceManager_.allNotesOff();
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            voiceManager_.allNotesOff();
        }
    }

    if (sampleCursor < numSamples)
        renderSegment(sampleCursor, numSamples - sampleCursor);

    // Update lock-free UI telemetry
    float peakL = 0.0f;
    float peakR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
        peakL = std::max(peakL, std::abs(left[i]));
    if (right != nullptr)
    {
        for (int i = 0; i < numSamples; ++i)
            peakR = std::max(peakR, std::abs(right[i]));
    }
    else
    {
        peakR = peakL;
    }

    telemetryPeakL_.store(peakL, std::memory_order_relaxed);
    telemetryPeakR_.store(peakR, std::memory_order_relaxed);
    telemetryActiveVoices_.store(voiceManager_.getActiveVoiceCount(), std::memory_order_relaxed);
    float posA = 0.0f, posB = 0.0f;
    voiceManager_.getLatestGrainPositions(posA, posB);
    telemetryGrainPosA_.store(posA, std::memory_order_relaxed);
    telemetryGrainPosB_.store(posB, std::memory_order_relaxed);
}

void GraintableSynthProcessor::setPitchBendFromUI(float normMinus1to1) noexcept
{
    currentPitchBendNorm_.store(std::clamp(normMinus1to1, -1.0f, 1.0f), std::memory_order_relaxed);
}

void GraintableSynthProcessor::setModWheelFromUI(float norm0to1) noexcept
{
    currentModWheelNorm_.store(std::clamp(norm0to1, 0.0f, 1.0f), std::memory_order_relaxed);
}

TelemetrySnapshot GraintableSynthProcessor::getTelemetry() const noexcept
{
    TelemetrySnapshot snap;
    snap.activeVoices = telemetryActiveVoices_.load(std::memory_order_relaxed);
    snap.peakLeft = telemetryPeakL_.load(std::memory_order_relaxed);
    snap.peakRight = telemetryPeakR_.load(std::memory_order_relaxed);
    snap.pitchBendNorm = currentPitchBendNorm_.load(std::memory_order_relaxed);
    snap.modWheelNorm = currentModWheelNorm_.load(std::memory_order_relaxed);
    snap.oscAGrainPos = telemetryGrainPosA_.load(std::memory_order_relaxed);
    snap.oscBGrainPos = telemetryGrainPosB_.load(std::memory_order_relaxed);
    snap.midiNoteOnCount = telemetryNoteCounter_.load(std::memory_order_relaxed);
    return snap;
}

juce::AudioProcessorEditor* GraintableSynthProcessor::createEditor()
{
    return new GraintableSynthEditor(*this);
}

void GraintableSynthProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    state.setProperty("presetName", presetManager_.getCurrentPresetName(), nullptr);
    state.setProperty("presetCategory", presetManager_.getCurrentPresetCategory(), nullptr);
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void GraintableSynthProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts_.state.getType()))
        {
            const auto tree = juce::ValueTree::fromXml(*xml);
            const auto pName = tree.getProperty("presetName", "Custom").toString();
            const auto pCat = tree.getProperty("presetCategory", "User").toString();
            apvts_.replaceState(tree);
            presetManager_.setCurrentPresetMeta(pName, pCat);
        }
    }
}

} // namespace graintable

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new graintable::GraintableSynthProcessor();
}
