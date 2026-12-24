#include "PluginProcessor/GraintableSynthProcessor.h"
#include "PluginEditor/GraintableSynthEditor.h"
#include "Parameters/ParameterIDs.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include <vector>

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

void setParam(graintable::GraintableSynthProcessor& proc, const char* id, float rawValue)
{
    if (auto* param = proc.getAPVTS().getParameter(id))
        param->setValueNotifyingHost(param->convertTo0to1(rawValue));
}

void testSampleRatesAndBuffers()
{
    const double rates[] = { 44100.0, 48000.0, 88200.0, 96000.0 };
    const int blockSizes[] = { 32, 64, 256, 1024 };

    for (double sr : rates)
    {
        for (int bs : blockSizes)
        {
            graintable::GraintableSynthProcessor proc;
            proc.prepareToPlay(sr, bs);

            juce::AudioBuffer<float> audio(2, bs);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);

            double maxPeak = 0.0;
            double sumSq = 0.0;
            bool allFinite = true;

            const int blocks = std::max(4, static_cast<int>(sr * 0.25) / bs);
            for (int b = 0; b < blocks; ++b)
            {
                if (b == 1)
                {
                    setParam(proc, graintable::params::oscAIndex, 42.0f);
                    setParam(proc, graintable::params::oscAMotion, 0.75f);
                    setParam(proc, graintable::params::oscAShift, 0.35f);
                }
                if (b == blocks - 2)
                    midi.addEvent(juce::MidiMessage::noteOff(1, 60), 0);

                proc.processBlock(audio, midi);
                midi.clear();

                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* ptr = audio.getReadPointer(ch);
                    for (int i = 0; i < bs; ++i)
                    {
                        if (!std::isfinite(ptr[i]))
                            allFinite = false;
                        maxPeak = std::max(maxPeak, static_cast<double>(std::abs(ptr[i])));
                        sumSq += static_cast<double>(ptr[i]) * static_cast<double>(ptr[i]);
                    }
                }
            }

            const double rms = std::sqrt(sumSq / static_cast<double>(blocks * bs * 2));
            const bool ok = allFinite && maxPeak <= 1.05 && rms > 0.01;
            check(ok, "Processor renders clean, finite, non-silent audio across SR and buffer size");
        }
    }
}

void testDualOscillatorSpreadAndStatePersistence()
{
    graintable::GraintableSynthProcessor proc;
    proc.prepareToPlay(48000.0, 256);

    setParam(proc, graintable::params::oscAOn, 1.0f);
    setParam(proc, graintable::params::oscBOn, 1.0f);
    setParam(proc, graintable::params::oscAShift, 0.4f);
    setParam(proc, graintable::params::oscBShift, -0.3f);
    setParam(proc, graintable::params::oscAIndex, 96.0f);
    setParam(proc, graintable::params::masterSpread, 1.0f);

    juce::AudioBuffer<float> audio(2, 256);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 57, 1.0f), 0);

    double diffLR = 0.0;
    for (int b = 0; b < 10; ++b)
    {
        proc.processBlock(audio, midi);
        midi.clear();
        for (int i = 0; i < 256; ++i)
            diffLR += std::abs(audio.getSample(0, i) - audio.getSample(1, i));
    }
    check(diffLR > 1.0, "Stereo Spread creates distinct L/R image when Osc A and Osc B differ");

    juce::MemoryBlock saved;
    proc.getStateInformation(saved);
    check(saved.getSize() > 0, "State information serializes to non-empty XML block");

    graintable::GraintableSynthProcessor restored;
    restored.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));

    const float idxRestored = restored.getAPVTS().getRawParameterValue(graintable::params::oscAIndex)->load();
    const float shiftRestored = restored.getAPVTS().getRawParameterValue(graintable::params::oscAShift)->load();
    const float spreadRestored = restored.getAPVTS().getRawParameterValue(graintable::params::masterSpread)->load();

    check(std::abs(idxRestored - 96.0f) < 0.05f
          && std::abs(shiftRestored - 0.4f) < 0.01f
          && std::abs(spreadRestored - 1.0f) < 0.01f,
          "State information restores exact parameter values");
}

void testPhase3FullSignalChainAndTempoChange()
{
    graintable::GraintableSynthProcessor proc;
    proc.prepareToPlay(48000.0, 256);

    setParam(proc, graintable::params::oscAOn, 1.0f);
    setParam(proc, graintable::params::oscBOn, 1.0f);
    setParam(proc, graintable::params::modAOn, 1.0f);
    setParam(proc, graintable::params::modAShift, 0.45f);
    setParam(proc, graintable::params::modAPitch, 0.05f);
    setParam(proc, graintable::params::modBOn, 1.0f);
    setParam(proc, graintable::params::modBSync, 1.0f);
    setParam(proc, graintable::params::modBRate, 8.0f / 15.0f);
    setParam(proc, graintable::params::modBFilter, 0.5f);
    setParam(proc, graintable::params::modBModA, 0.4f);

    setParam(proc, graintable::params::fltAOn, 1.0f);
    setParam(proc, graintable::params::fltAFreq, 1800.0f);
    setParam(proc, graintable::params::fltARes, 0.55f);
    setParam(proc, graintable::params::fltBOn, 1.0f);
    setParam(proc, graintable::params::fltBMode, 2.0f);
    setParam(proc, graintable::params::fltBFreq, 420.0f);
    setParam(proc, graintable::params::fltBRes, 0.65f);

    setParam(proc, graintable::params::fenvAmount, 0.5f);
    setParam(proc, graintable::params::shaperOn, 1.0f);
    setParam(proc, graintable::params::shaperMode, 1.0f);
    setParam(proc, graintable::params::shaperAmt, 0.45f);

    setParam(proc, graintable::params::routeOscAToA, 1.0f);
    setParam(proc, graintable::params::routeOscBToB, 1.0f);
    setParam(proc, graintable::params::routeFilterBToA, 1.0f);

    juce::AudioBuffer<float> audio(2, 256);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 55, 0.9f), 0);
    midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, 90), 64);

    bool allFinite = true;
    double sumSq = 0.0;

    for (int b = 0; b < 30; ++b)
    {
        const double bpm = (b < 15) ? 110.0 : 165.0;
        proc.setFallbackTempoInfo({ bpm, static_cast<double>(b) * 0.1, true });
        proc.processBlock(audio, midi);
        midi.clear();

        for (int ch = 0; ch < 2; ++ch)
        {
            const float* ptr = audio.getReadPointer(ch);
            for (int i = 0; i < 256; ++i)
            {
                if (!std::isfinite(ptr[i]))
                    allFinite = false;
                sumSq += static_cast<double>(ptr[i]) * static_cast<double>(ptr[i]);
            }
        }
    }

    const double rms = std::sqrt(sumSq / static_cast<double>(30 * 256 * 2));
    check(allFinite && rms > 0.01 && rms < 1.0,
          "Full Phase 3 chain (Mod A/B + Tempo change + Shaper + Series Filters) renders clean bounded audio");

    juce::MemoryBlock saved;
    proc.getStateInformation(saved);
    graintable::GraintableSynthProcessor restored;
    restored.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    const bool seriesRestored = restored.getAPVTS().getRawParameterValue(graintable::params::routeFilterBToA)->load() >= 0.5f;
    const float shaperAmtRestored = restored.getAPVTS().getRawParameterValue(graintable::params::shaperAmt)->load();
    check(seriesRestored && std::abs(shaperAmtRestored - 0.45f) < 0.01f,
          "Phase 3 routing and shaper parameters restore accurately from state");
}

void testAllParametersAndPresets()
{
    graintable::GraintableSynthProcessor proc;
    proc.prepareToPlay(48000.0, 256);

    // 1. Unique stable Parameter IDs
    std::set<juce::String> seenIds;
    bool allUnique = true;
    for (auto* p : proc.getParameters())
    {
        if (auto* pid = dynamic_cast<juce::AudioProcessorParameterWithID*>(p))
        {
            if (!seenIds.insert(pid->paramID).second)
                allUnique = false;
        }
    }
    check(allUnique && seenIds.size() >= 70, "All VST3 parameter IDs are unique and registered");

    // 2. Load & render every factory preset (25 total: Init + 24 factory presets)
    auto& pm = proc.getPresetManager();
    check(pm.getNumPresets() >= 25, "PresetManager includes Init + 24 original factory presets");

    bool allPresetsClean = true;
    juce::AudioBuffer<float> audio(2, 256);
    for (int i = 0; i < pm.getNumPresets(); ++i)
    {
        pm.loadPreset(i);
        proc.prepareToPlay(48000.0, 256);

        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 64, 0.80f), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 67, 0.80f), 0);

        double sumSq = 0.0;
        double maxAbs = 0.0;
        bool finite = true;
        constexpr int presetBlocks = 64; // ~0.34s at 48 kHz so slow-attack pads build up
        for (int b = 0; b < presetBlocks; ++b)
        {
            if (b == presetBlocks - 8)
            {
                midi.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
                midi.addEvent(juce::MidiMessage::noteOff(1, 64), 0);
                midi.addEvent(juce::MidiMessage::noteOff(1, 67), 0);
            }
            proc.processBlock(audio, midi);
            midi.clear();

            for (int ch = 0; ch < 2; ++ch)
            {
                const float* ptr = audio.getReadPointer(ch);
                for (int s = 0; s < 256; ++s)
                {
                    if (!std::isfinite(ptr[s]))
                        finite = false;
                    maxAbs = std::max(maxAbs, static_cast<double>(std::abs(ptr[s])));
                    sumSq += static_cast<double>(ptr[s]) * static_cast<double>(ptr[s]);
                }
            }
        }
        const double rms = std::sqrt(sumSq / static_cast<double>(presetBlocks * 256 * 2));
        if (!finite || maxAbs > 1.05 || rms < 0.001)
        {
            std::cerr << "  [PRESET FAIL] idx=" << i << " name=" << pm.getPreset(i).name
                      << " finite=" << finite << " maxAbs=" << maxAbs << " rms=" << rms << "\n";
            allPresetsClean = false;
        }
    }
    check(allPresetsClean, "All 25 factory presets render finite, bounded, audible audio");

    // 3. Preset JSON file save & reload round-trip
    pm.loadPreset(3);
    const auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("graintable_roundtrip_test.gtpreset");
    const bool savedOk = pm.savePresetToFile(tempFile, "Test Custom Patch", "User");
    pm.initPatch();
    const bool loadedOk = pm.loadPresetFromFile(tempFile);
    const bool nameMatched = (pm.getCurrentPresetName() == "Test Custom Patch");
    const float shaperRestored = proc.getAPVTS().getRawParameterValue(graintable::params::shaperAmt)->load();
    tempFile.deleteFile();
    check(savedOk && loadedOk && nameMatched && std::abs(shaperRestored - 0.62f) < 0.02f,
          "Preset JSON save/load round-trip preserves preset metadata and parameters");
}

void testEditorInstantiationScalingAndPainting()
{
    graintable::GraintableSynthProcessor proc;
    proc.prepareToPlay(48000.0, 256);

    std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
    check(editor != nullptr, "Processor creates custom GraintableSynthEditor");
    if (editor != nullptr)
    {
        editor->setSize(graintable::GraintableSynthEditor::kBaseWidth,
                        graintable::GraintableSynthEditor::kBaseHeight);
        editor->resized();

        juce::Image img(juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true, juce::SoftwareImageType());
        juce::Graphics g(img);
        editor->paintEntireComponent(g, false);

        // Verify non-blank UI rendered (sample pixels across faceplate)
        const auto c1 = img.getPixelAt(100, 100);
        const auto c2 = img.getPixelAt(400, 80);
        const bool painted = (c1.getAlpha() > 0 && (c1.getRed() > 0 || c1.getGreen() > 0 || c1.getBlue() > 0))
                          || (c2.getAlpha() > 0 && (c2.getRed() > 0 || c2.getGreen() > 0 || c2.getBlue() > 0));
        check(painted, "Editor paints non-blank custom Malstrom-inspired interface");

        // Test DPI/resolution resizing (1240x450 aspect ratio) and collapsible keyboard toggle
        if (auto* malEditor = dynamic_cast<graintable::GraintableSynthEditor*>(editor.get()))
        {
            malEditor->setKeyboardVisible(true);
            check(malEditor->isKeyboardVisible() && malEditor->getHeight() == graintable::GraintableSynthEditor::kExpandedHeight,
                  "Keyboard toggle expands editor drawer cleanly");
            malEditor->setKeyboardVisible(false);
            check(!malEditor->isKeyboardVisible() && malEditor->getHeight() == graintable::GraintableSynthEditor::kBaseHeight,
                  "Keyboard toggle collapses editor back to authentic rack ratio");
        }
        editor->setSize(1050, 390);
        editor->resized();
        editor->setSize(1750, 650);
        editor->resized();
        check(editor->getWidth() == 1750 && editor->getHeight() == 650,
              "Editor scales cleanly across target resolutions");
    }

    // Verify virtual/PC keyboard state triggers real audio through processBlock
    proc.getKeyboardState().noteOn(1, 60, 0.9f);
    juce::AudioBuffer<float> kbBuf(2, 256);
    juce::MidiBuffer emptyMidi;
    double kbEnergy = 0.0;
    for (int b = 0; b < 6; ++b)
    {
        proc.processBlock(kbBuf, emptyMidi);
        emptyMidi.clear();
        for (int s = 0; s < 256; ++s)
            kbEnergy += static_cast<double>(kbBuf.getSample(0, s)) * static_cast<double>(kbBuf.getSample(0, s));
    }
    proc.getKeyboardState().noteOff(1, 60, 0.0f);
    check(kbEnergy > 0.01, "On-screen / PC QWERTY MidiKeyboardState produces audible audio");
}

void testCompiledVST3PluginLoad()
{
    // Locate compiled VST3 bundle relative to test executable directory (single-config or multi-config)
    const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    auto vst3File = exeDir.getChildFile("GraintableSynth_artefacts")
                          .getChildFile("Release")
                          .getChildFile("VST3")
                          .getChildFile("Graintable Synthesizer.vst3");
    if (!vst3File.exists())
    {
        vst3File = exeDir.getParentDirectory()
                         .getChildFile("GraintableSynth_artefacts")
                         .getChildFile("Release")
                         .getChildFile("VST3")
                         .getChildFile("Graintable Synthesizer.vst3");
    }

    if (!vst3File.exists())
    {
        std::cout << "[INFO] VST3 bundle not found at " << vst3File.getFullPathName() << " — skipping host load check\n";
        return;
    }

    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();

    juce::OwnedArray<juce::PluginDescription> descriptions;
    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto* fmt = formatManager.getFormat(i);
        if (fmt->getName().containsIgnoreCase("VST3"))
            fmt->findAllTypesForFile(descriptions, vst3File.getFullPathName());
    }

    check(!descriptions.isEmpty(), "Compiled .vst3 bundle scans cleanly in VST3PluginFormat");

    if (!descriptions.isEmpty())
    {
        juce::String error;
        auto instance = formatManager.createPluginInstance(*descriptions[0], 48000.0, 256, error);
        check(instance != nullptr && error.isEmpty(), "Compiled .vst3 plugin instantiates cleanly in VST3 host");

        if (instance != nullptr)
        {
            instance->prepareToPlay(48000.0, 256);
            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.9f), 0);

            double sumSq = 0.0;
            for (int b = 0; b < 8; ++b)
            {
                instance->processBlock(buf, midi);
                midi.clear();
                for (int s = 0; s < 256; ++s)
                    sumSq += static_cast<double>(buf.getSample(0, s)) * static_cast<double>(buf.getSample(0, s));
            }
            check(sumSq > 0.01, "Loaded .vst3 instance produces real audio from MIDI NoteOn");
            instance->releaseResources();
        }
    }
}

} // namespace

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    if (argc == 3 && std::string(argv[1]) == "--export-presets")
    {
        graintable::GraintableSynthProcessor proc;
        const bool ok = proc.getPresetManager().exportFactoryPresetsToDirectory(juce::File(argv[2]));
        std::cout << (ok ? "Exported factory presets to " : "Failed exporting presets to ") << argv[2] << "\n";
        return ok ? 0 : 1;
    }

    if (argc == 3 && (std::string(argv[1]) == "--render-ui" || std::string(argv[1]) == "--render-ui-keys"))
    {
        graintable::GraintableSynthProcessor proc;
        proc.prepareToPlay(48000.0, 256);
        std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
        if (auto* malEditor = dynamic_cast<graintable::GraintableSynthEditor*>(editor.get()))
        {
            if (std::string(argv[1]) == "--render-ui-keys")
                malEditor->setKeyboardVisible(true);
        }
        editor->resized();
        juce::Image img(juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true, juce::SoftwareImageType());
        juce::Graphics g(img);
        editor->paintEntireComponent(g, false);
        juce::File out(argv[2]);
        out.getParentDirectory().createDirectory();
        juce::FileOutputStream stream(out);
        if (stream.openedOk())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream(img, stream);
            std::cout << "Rendered UI to " << argv[2] << "\n";
            return 0;
        }
        return 1;
    }

    if (argc == 3 && std::string(argv[1]) == "--render-square4-c4")
    {
        graintable::GraintableSynthProcessor proc;
        proc.prepareToPlay(48000.0, 256);
        proc.getPresetManager().initPatch();
        if (auto* p = proc.getAPVTS().getParameter(graintable::params::oscATable))
        {
            const int idx = proc.getVoiceManager().getLibrary().findTableIndexById("analog_square_x4");
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(idx)));
        }

        const int totalSamples = 48000 * 3 + 12000; // 3.25 s
        juce::AudioBuffer<float> full(2, totalSamples);
        full.clear();

        juce::AudioBuffer<float> blk(2, 256);
        for (int pos = 0; pos < totalSamples; pos += 256)
        {
            blk.clear();
            juce::MidiBuffer midi;
            if (pos == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.90f), 0);
            proc.processBlock(blk, midi);
            const int nCopy = std::min(256, totalSamples - pos);
            for (int ch = 0; ch < 2; ++ch)
                full.copyFrom(ch, pos, blk, ch, 0, nCopy);
        }

        juce::File out(argv[2]);
        out.getParentDirectory().createDirectory();
        if (out.existsAsFile()) out.deleteFile();
        auto stream = std::make_unique<juce::FileOutputStream>(out);
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer(
            wav.createWriterFor(stream.get(), 48000.0, 2, 24, {}, 0));
        if (writer != nullptr)
        {
            stream.release();
            writer->writeFromAudioSampleBuffer(full, 0, totalSamples);
            std::cout << "Rendered Square*4 C4 WAV to " << argv[2] << "\n";
            return 0;
        }
        return 1;
    }

    testSampleRatesAndBuffers();
    testDualOscillatorSpreadAndStatePersistence();
    testPhase3FullSignalChainAndTempoChange();
    testAllParametersAndPresets();
    testEditorInstantiationScalingAndPainting();
    testCompiledVST3PluginLoad();

    if (failures > 0)
    {
        std::cerr << "\nTotal failures: " << failures << "\n";
        return 1;
    }

    std::cout << "\nAll Graintable Plugin Audio/Preset/UI/VST3 tests passed!\n";
    return 0;
}
