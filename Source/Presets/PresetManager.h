#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include <map>
#include <string>
#include <vector>

namespace graintable::presets
{

struct PresetData
{
    juce::String name;
    juce::String category;
    juce::String author = "Factory";
    std::map<juce::String, float> parameters;
    juce::File sourceFile;
    bool isFactory = false;
};

class PresetManager
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvts);

    void initPatch();
    void loadPreset(int index);
    bool loadPresetFromFile(const juce::File& file);
    bool savePresetToFile(const juce::File& file,
                          const juce::String& name,
                          const juce::String& category);
    bool exportFactoryPresetsToDirectory(const juce::File& directory) const;
    void rescanUserPresets();

    [[nodiscard]] int getNumPresets() const noexcept { return static_cast<int>(presets_.size()); }
    [[nodiscard]] const PresetData& getPreset(int index) const;
    [[nodiscard]] int getCurrentPresetIndex() const noexcept { return currentIndex_; }
    [[nodiscard]] juce::String getCurrentPresetName() const { return currentName_; }
    [[nodiscard]] juce::String getCurrentPresetCategory() const { return currentCategory_; }
    void setCurrentPresetMeta(const juce::String& name, const juce::String& category);

    [[nodiscard]] juce::String serializePresetToJson(const PresetData& preset) const;
    [[nodiscard]] static bool deserializePresetFromJson(const juce::String& jsonText, PresetData& outPreset);

    [[nodiscard]] juce::File getUserPresetsDirectory() const;

private:
    void buildFactoryPresets();
    void applyPreset(const PresetData& preset);
    PresetData captureCurrentAsPreset(const juce::String& name, const juce::String& category) const;

    juce::AudioProcessorValueTreeState& apvts_;
    std::vector<PresetData> factoryPresets_;
    std::vector<PresetData> presets_;
    int currentIndex_ = 0;
    juce::String currentName_ = "Init Graintable";
    juce::String currentCategory_ = "Init";
};

} // namespace graintable::presets
