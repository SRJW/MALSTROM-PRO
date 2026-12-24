#include "UI/CustomComponents/CustomButton.h"

#include <algorithm>

namespace graintable::ui
{

CustomButton::CustomButton(Style style,
                           const juce::String& labelText,
                           const juce::String& tooltipText)
    : style_(style),
      labelText_(labelText),
      button_(*this)
{
    setTooltip(tooltipText);
    button_.setWantsKeyboardFocus(false);
    button_.setTooltip(tooltipText);
    button_.onClick = [this]()
    {
        if (onClick_)
            onClick_();
        if (onStateChange_)
            onStateChange_();
        repaint();
    };
    addAndMakeVisible(button_);
    button_.setBounds(0, 0, 1, 1); // Handled through CustomButton mouse events for exact hit target
    button_.setInterceptsMouseClicks(false, false);
}

void CustomButton::bindToggle(juce::AudioProcessorValueTreeState& apvts, const char* paramId)
{
    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, paramId, button_);
    repaint();
}

void CustomButton::setOnClick(std::function<void()> cb)
{
    onClick_ = std::move(cb);
}

void CustomButton::setOnStateChange(std::function<void()> cb)
{
    onStateChange_ = std::move(cb);
}

void CustomButton::mouseEnter(const juce::MouseEvent&) { hovered_ = true; repaint(); }
void CustomButton::mouseExit(const juce::MouseEvent&)  { hovered_ = false; pressed_ = false; repaint(); }
void CustomButton::mouseDown(const juce::MouseEvent&)  { pressed_ = true; repaint(); }
void CustomButton::mouseUp(const juce::MouseEvent& e)
{
    const bool hit = getLocalBounds().contains(e.getPosition());
    pressed_ = false;
    if (hit)
    {
        if (attachment_ != nullptr)
            button_.triggerClick();
        else if (onClick_)
            onClick_();
    }
    repaint();
}

void CustomButton::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    const bool isOn = button_.getToggleState();

    auto drawCapsule = [&](juce::Rectangle<float> cap)
    {
        auto top = Palette::silverBtnTop;
        auto bot = Palette::silverBtnBot;
        if (pressed_)      { top = top.darker(0.18f); bot = bot.darker(0.18f); }
        else if (hovered_) { top = top.brighter(0.08f); bot = bot.brighter(0.08f); }

        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(cap.expanded(0.6f), 2.0f);
        juce::ColourGradient grad(top, cap.getX(), cap.getY(), bot, cap.getX(), cap.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(cap, 2.0f);
        g.setColour(hovered_ ? Palette::labelDark : Palette::borderDark);
        g.drawRoundedRectangle(cap, 2.0f, 0.9f);
    };

    if (style_ == Style::PowerSquare || style_ == Style::RouteSquare)
    {
        const float side = std::min(bounds.getWidth(), bounds.getHeight());
        const auto sq = bounds.withSizeKeepingCentre(side, side);
        g.setColour(Palette::panelDark);
        g.fillRoundedRectangle(sq, 1.8f);
        g.setColour(hovered_ ? Palette::borderLight : Palette::labelDark);
        g.drawRoundedRectangle(sq, 1.8f, 1.0f);

        const auto led = sq.reduced(2.6f);
        if (isOn)
        {
            g.setColour(Palette::amberGlow.withAlpha(0.50f));
            g.fillRoundedRectangle(led.expanded(1.0f), 1.2f);
            g.setColour(Palette::amberBright);
        }
        else
        {
            g.setColour(Palette::amberDim.darker(0.25f));
        }
        g.fillRoundedRectangle(led, 0.9f);
        return;
    }

    if (style_ == Style::SmallTopCapsule || style_ == Style::ModeSlit)
    {
        const float btnW = std::min(bounds.getWidth() - 2.0f, 36.0f);
        const float btnH = 14.0f;
        const auto cap = juce::Rectangle<float>(bounds.getCentreX() - btnW * 0.5f, bounds.getY() + 1.0f, btnW, btnH);
        drawCapsule(cap);

        const auto slit = cap.withSizeKeepingCentre(11.0f, 3.6f);
        g.setColour(Palette::labelDark);
        g.fillRect(slit.expanded(0.6f));
        if (style_ == Style::SmallTopCapsule)
        {
            g.setColour(isOn ? Palette::amberBright : Palette::amberDim);
            g.fillRect(slit);
        }

        g.setColour(Palette::labelDark);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawFittedText(labelText_, bounds.withTrimmedTop(btnH + 2.0f).toNearestInt(),
                         juce::Justification::centred, 1, 0.72f);
        return;
    }

    if (style_ == Style::SideCapsule)
    {
        const auto cap = juce::Rectangle<float>(bounds.getX() + 1.0f, bounds.getCentreY() - 7.0f, 28.0f, 14.0f);
        drawCapsule(cap);

        const auto slit = cap.withSizeKeepingCentre(10.0f, 3.6f);
        g.setColour(Palette::labelDark);
        g.fillRect(slit.expanded(0.6f));
        g.setColour(isOn ? Palette::amberBright : Palette::amberDim);
        g.fillRect(slit);

        g.setColour(Palette::labelDark);
        g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
        g.drawFittedText(labelText_, bounds.withTrimmedLeft(33.0f).toNearestInt(),
                         juce::Justification::centredLeft, 1, 0.75f);
        return;
    }

    // Momentary button icons (ArrowUp, ArrowDown, IconFolder, IconSave)
    drawCapsule(bounds);
    const auto c = bounds.getCentre();
    g.setColour(Palette::labelDark);

    if (style_ == Style::ArrowUp || style_ == Style::ArrowDown)
    {
        const float r = std::min(bounds.getWidth(), bounds.getHeight()) * 0.25f;
        juce::Path tri;
        if (style_ == Style::ArrowUp)
            tri.addTriangle(c.x, c.y - r, c.x - r, c.y + r * 0.75f, c.x + r, c.y + r * 0.75f);
        else
            tri.addTriangle(c.x, c.y + r, c.x - r, c.y - r * 0.75f, c.x + r, c.y - r * 0.75f);
        g.fillPath(tri);
    }
    else if (style_ == Style::IconFolder)
    {
        const auto r = bounds.reduced(5.0f, 5.5f);
        juce::Path p;
        p.startNewSubPath(r.getX(), r.getY() + 2.0f);
        p.lineTo(r.getX() + r.getWidth() * 0.42f, r.getY() + 2.0f);
        p.lineTo(r.getX() + r.getWidth() * 0.55f, r.getY());
        p.lineTo(r.getRight(), r.getY());
        p.lineTo(r.getRight(), r.getBottom());
        p.lineTo(r.getX(), r.getBottom());
        p.closeSubPath();
        g.strokePath(p, juce::PathStrokeType(1.3f));
    }
    else if (style_ == Style::IconSave)
    {
        const auto r = bounds.reduced(5.0f, 5.0f);
        g.drawRect(r, 1.2f);
        g.fillRect(r.getX() + 2.5f, r.getY() + 1.0f, r.getWidth() - 5.0f, r.getHeight() * 0.38f);
        g.drawRect(r.getX() + 2.5f, r.getBottom() - r.getHeight() * 0.42f, r.getWidth() - 5.0f, r.getHeight() * 0.42f, 1.0f);
    }
}

} // namespace graintable::ui
