#include "UI/CustomComponents/CustomSlider.h"

#include <algorithm>
#include <cmath>

namespace graintable::ui
{

CustomSlider::CustomSlider(Style style,
                           const juce::String& labelText,
                           const juce::String& tooltipText,
                           bool inGreenWell)
    : style_(style),
      labelText_(labelText),
      inGreenWell_(inGreenWell)
{
    setTooltip(tooltipText);

    if (style_ == Style::VerticalFader || style_ == Style::HorizontalIndex)
    {
        slider_.setSliderStyle(style_ == Style::VerticalFader ? juce::Slider::LinearVertical
                                                              : juce::Slider::LinearHorizontal);
        slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider_.setPopupDisplayEnabled(true, true, nullptr);
        slider_.setWantsKeyboardFocus(false);
        slider_.setTooltip(tooltipText);
        slider_.setAlpha(0.0f); // CustomSlider::paint renders exact pixel geometry
        slider_.onValueChange = [this]() { repaint(); };
        addAndMakeVisible(slider_);
    }
}

void CustomSlider::bindToParam(juce::AudioProcessorValueTreeState& apvts, const char* paramId)
{
    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
    repaint();
}

void CustomSlider::setWheelCallback(std::function<void(float)> onChange)
{
    onWheelChange_ = std::move(onChange);
}

void CustomSlider::setExternalWheelValue(float value) noexcept
{
    if (wheelDragging_ || (style_ != Style::PitchBendWheel && style_ != Style::ModWheel))
        return;

    const bool isPB = (style_ == Style::PitchBendWheel);
    const float clamped = isPB ? std::clamp(value, -1.0f, 1.0f) : std::clamp(value, 0.0f, 1.0f);
    if (std::abs(clamped - wheelValue_) > 0.005f)
    {
        wheelValue_ = clamped;
        repaint();
    }
}

void CustomSlider::updateWheelFromY(float y)
{
    const float h = static_cast<float>(std::max(1, getHeight() - 8));
    const float norm = 1.0f - std::clamp((y - 4.0f) / h, 0.0f, 1.0f);
    wheelValue_ = (style_ == Style::PitchBendWheel) ? (norm * 2.0f - 1.0f) : norm;
    if (onWheelChange_)
        onWheelChange_(wheelValue_);
    repaint();
}

void CustomSlider::mouseDown(const juce::MouseEvent& e)
{
    if (style_ == Style::PitchBendWheel || style_ == Style::ModWheel)
    {
        wheelDragging_ = true;
        updateWheelFromY(static_cast<float>(e.y));
    }
}

void CustomSlider::mouseDrag(const juce::MouseEvent& e)
{
    if (style_ == Style::PitchBendWheel || style_ == Style::ModWheel)
        updateWheelFromY(static_cast<float>(e.y));
}

void CustomSlider::mouseUp(const juce::MouseEvent&)
{
    if (style_ == Style::PitchBendWheel || style_ == Style::ModWheel)
    {
        wheelDragging_ = false;
        if (style_ == Style::PitchBendWheel)
        {
            wheelValue_ = 0.0f;
            if (onWheelChange_)
                onWheelChange_(0.0f);
            repaint();
        }
    }
}

void CustomSlider::resized()
{
    if (style_ == Style::VerticalFader || style_ == Style::HorizontalIndex)
        slider_.setBounds(getLocalBounds());
}

void CustomSlider::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    if (style_ == Style::PitchBendWheel || style_ == Style::ModWheel)
    {
        const auto slot = b.reduced(1.0f);
        g.setColour(Palette::lcdBg);
        g.fillRoundedRectangle(slot, 2.5f);
        drawBevelGroove(g, slot, true);

        const auto wheelRect = slot.reduced(3.0f, 3.0f);
        juce::ColourGradient cylGrad(juce::Colour(0xff101410), wheelRect.getX(), wheelRect.getY(),
                                     juce::Colour(0xff101410), wheelRect.getX(), wheelRect.getBottom(), false);
        cylGrad.addColour(0.28, juce::Colour(0xff343c32));
        cylGrad.addColour(0.50, juce::Colour(0xff626c5e));
        cylGrad.addColour(0.72, juce::Colour(0xff343c32));
        g.setGradientFill(cylGrad);
        g.fillRoundedRectangle(wheelRect, 1.5f);

        g.setColour(Palette::borderLight.withAlpha(0.22f));
        g.drawVerticalLine(static_cast<int>(wheelRect.getX() + 1.0f), wheelRect.getY() + 2.0f, wheelRect.getBottom() - 2.0f);

        for (float y = wheelRect.getY() + 3.0f; y < wheelRect.getBottom() - 2.0f; y += 3.5f)
        {
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.drawHorizontalLine(static_cast<int>(y), wheelRect.getX() + 1.0f, wheelRect.getRight() - 1.0f);
            g.setColour(Palette::borderLight.withAlpha(0.14f));
            g.drawHorizontalLine(static_cast<int>(y + 1.0f), wheelRect.getX() + 2.0f, wheelRect.getRight() - 2.0f);
        }

        const float normPos = (style_ == Style::PitchBendWheel) ? (0.5f * (wheelValue_ + 1.0f)) : wheelValue_;
        const float notchY = wheelRect.getBottom() - 4.0f - normPos * std::max(4.0f, wheelRect.getHeight() - 8.0f);
        const auto notch = juce::Rectangle<float>(wheelRect.getX() + 1.0f, notchY - 2.5f,
                                                  wheelRect.getWidth() - 2.0f, 5.0f);
        g.setColour(Palette::labelDark);
        g.fillRect(notch.expanded(0.0f, 1.0f));
        g.setColour(Palette::knobCream);
        g.fillRoundedRectangle(notch, 1.0f);
        return;
    }

    const float norm = static_cast<float>(slider_.valueToProportionOfLength(slider_.getValue()));

    if (style_ == Style::VerticalFader)
    {
        const auto area = b.withTrimmedBottom(labelText_.isNotEmpty() ? 13.0f : 0.0f);
        const float cx = area.getCentreX();
        const float trackW = 3.5f;
        const auto track = juce::Rectangle<float>(cx - trackW * 0.5f, area.getY() + 6.0f,
                                                  trackW, std::max(10.0f, area.getHeight() - 12.0f));

        const auto tickCol = inGreenWell_ ? Palette::faceplateTop.withAlpha(0.55f) : Palette::labelDark.withAlpha(0.68f);
        for (int t = 0; t <= 8; ++t)
        {
            const float ty = track.getY() + (static_cast<float>(t) / 8.0f) * track.getHeight();
            const float half = (t % 2 == 0) ? 7.5f : 4.5f;
            g.setColour(tickCol);
            g.drawHorizontalLine(static_cast<int>(ty), cx - half, cx + half);
        }

        g.setColour(Palette::lcdBg);
        g.fillRect(track);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.drawRect(track, 0.8f);

        const float capPos = track.getBottom() - norm * track.getHeight();
        const float capW = std::min(area.getWidth() - 2.0f, 18.0f);
        const float capH = 9.0f;
        const auto cap = juce::Rectangle<float>(cx - capW * 0.5f, capPos - capH * 0.5f, capW, capH);

        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(cap.translated(1.0f, 1.8f), 1.5f);
        juce::ColourGradient capGrad(Palette::knobBody.brighter(0.32f), cap.getX(), cap.getY(),
                                     Palette::knobBody.darker(0.42f), cap.getX(), cap.getBottom(), false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cap, 1.5f);
        g.setColour(Palette::labelDark);
        g.drawRoundedRectangle(cap, 1.5f, 0.9f);
        g.setColour(Palette::labelLight);
        g.drawLine(cap.getX() + 2.0f, cap.getCentreY(), cap.getRight() - 2.0f, cap.getCentreY(), 1.4f);

        if (labelText_.isNotEmpty())
        {
            g.setColour(inGreenWell_ ? Palette::labelLight : Palette::labelDark);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(labelText_, getLocalBounds().removeFromBottom(13), juce::Justification::centred);
        }
        return;
    }

    // HorizontalIndex: hatched green trough + dark rail + cap + bottom "index" label
    const auto area = b.withTrimmedBottom(labelText_.isNotEmpty() ? 13.0f : 0.0f);
    const auto well = area.reduced(1.0f, 2.0f);
    const float cy = well.getCentreY();

    g.setColour(Palette::wellGreenBot);
    g.fillRoundedRectangle(well, well.getHeight() * 0.45f);
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clipP;
        clipP.addRoundedRectangle(well.reduced(1.0f), well.getHeight() * 0.42f);
        g.reduceClipRegion(clipP);
        g.setColour(Palette::wellGreenTop.brighter(0.20f).withAlpha(0.45f));
        for (float hx = well.getX() - 16.0f; hx < well.getRight() + 16.0f; hx += 6.0f)
            g.drawLine(hx, well.getBottom(), hx + 12.0f, well.getY(), 1.6f);
    }
    drawBevelGroove(g, well, true);

    const float trackH = 4.0f;
    const auto track = juce::Rectangle<float>(well.getX() + 7.0f, cy - trackH * 0.5f,
                                              well.getWidth() - 14.0f, trackH);
    g.setColour(Palette::lcdBg);
    g.fillRect(track);

    const float capPos = track.getX() + norm * track.getWidth();
    const float capW = 9.0f;
    const float capH = std::min(area.getHeight() - 2.0f, 17.0f);
    const auto cap = juce::Rectangle<float>(capPos - capW * 0.5f, cy - capH * 0.5f, capW, capH);

    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(cap.translated(1.0f, 1.5f), 1.5f);
    juce::ColourGradient capGrad(Palette::knobBody.brighter(0.32f), cap.getX(), cap.getY(),
                                 Palette::knobBody.darker(0.42f), cap.getX(), cap.getBottom(), false);
    g.setGradientFill(capGrad);
    g.fillRoundedRectangle(cap, 1.5f);
    g.setColour(Palette::labelDark);
    g.drawRoundedRectangle(cap, 1.5f, 0.9f);
    g.setColour(Palette::labelLight);
    g.drawLine(cap.getCentreX(), cap.getY() + 2.0f, cap.getCentreX(), cap.getBottom() - 2.0f, 1.4f);

    if (labelText_.isNotEmpty())
    {
        g.setColour(Palette::labelDark);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(labelText_, getLocalBounds().removeFromBottom(13), juce::Justification::centred);
    }
}

} // namespace graintable::ui
