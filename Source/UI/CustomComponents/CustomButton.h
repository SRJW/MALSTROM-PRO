#pragma once

#include "UI/MalstromLookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace graintable::ui
{

class CustomButton final : public juce::Component,
                           public juce::SettableTooltipClient
{
public:
    enum class Style
    {
        PowerSquare,
        RouteSquare,
        SmallTopCapsule,   // capsule + LED + label below (1-shot, sync, inv, env, kbd)
        SideCapsule,       // capsule + LED + label right (legato)
        ModeSlit,          // capsule + dark slit + "mode" below
        ArrowUp,
        ArrowDown,
        IconFolder,
        IconSave
    };

    CustomButton(Style style,
                 const juce::String& labelText = "",
                 const juce::String& tooltipText = "");

    void bindToggle(juce::AudioProcessorValueTreeState& apvts, const char* paramId);
    void setOnClick(std::function<void()> cb);
    void setOnStateChange(std::function<void()> cb);

    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    [[nodiscard]] bool getToggleState() const noexcept { return button_.getToggleState(); }

private:
    class InternalBtn final : public juce::ToggleButton
    {
    public:
        explicit InternalBtn(CustomButton& owner) : owner_(owner) {}
        void paintButton(juce::Graphics&, bool, bool) override {}
        void buttonStateChanged() override { owner_.repaint(); }
    private:
        CustomButton& owner_;
    };

    Style style_;
    juce::String labelText_;
    InternalBtn button_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment_;
    std::function<void()> onClick_;
    std::function<void()> onStateChange_;
    bool hovered_ = false;
    bool pressed_ = false;
};

} // namespace graintable::ui
