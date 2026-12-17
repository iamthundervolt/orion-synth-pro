#pragma once

#include <JuceHeader.h>
#include <BinaryData.h>
#include <cmath>
#include <functional>

namespace OrionColors
{
    inline const juce::Colour bgTop        { 0xff19191d };
    inline const juce::Colour bgBottom     { 0xff101013 };
    inline const juce::Colour outerBezel   { 0xff09090b };
    inline const juce::Colour panelModule  { 0xff1d1d21 };
    inline const juce::Colour screenBg     { 0xff0c0c0e };
    inline const juce::Colour amberBright  { 0xffffa63b };
    inline const juce::Colour amberCore    { 0xffff8317 };
    inline const juce::Colour amberGlow    { 0xffff6200 };
    inline const juce::Colour ivoryText    { 0xffeae6dc };
    inline const juce::Colour labelWhite   { 0xffd7d4cc };
    inline const juce::Colour tickGrey     { 0xff9b9992 };
    inline const juce::Colour keyWhiteTop  { 0xfff1ece1 };
    inline const juce::Colour keyWhiteBot  { 0xffdcd4c2 };
    inline const juce::Colour keyBlackTop  { 0xff2b2b30 };
    inline const juce::Colour keyBlackBot  { 0xff111114 };
}

class OrionLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OrionLookAndFeel()
    {
        const auto* data = reinterpret_cast<const unsigned char*>(BinaryData::UnifrakturMaguntiaRegular_ttf);
        const auto size = BinaryData::UnifrakturMaguntiaRegular_ttfSize;
        if (data != nullptr && size > 12 &&
            ((data[0] == 0x00 && data[1] == 0x01 && data[2] == 0x00 && data[3] == 0x00) ||
             (data[0] == 'O' && data[1] == 'T' && data[2] == 'T' && data[3] == 'O')))
        {
            blackletterTypeface = juce::Typeface::createSystemTypefaceFor(data, size);
        }
    }

    juce::Font getLogoFont(float height) const
    {
        if (blackletterTypeface != nullptr)
            return juce::Font(juce::FontOptions(blackletterTypeface).withHeight(height));
        return juce::Font(juce::FontOptions(height, juce::Font::bold));
    }

    static void drawGlowingLine(juce::Graphics& g, juce::Line<float> line, float thickness = 1.4f, float glowAlpha = 0.55f)
    {
        g.setColour(OrionColors::amberGlow.withAlpha(glowAlpha * 0.18f));
        g.drawLine(line, thickness * 6.0f);
        g.setColour(OrionColors::amberGlow.withAlpha(glowAlpha * 0.38f));
        g.drawLine(line, thickness * 3.0f);
        g.setColour(OrionColors::amberCore.withAlpha(0.92f));
        g.drawLine(line, thickness);
    }

    static void drawGlowingRoundedRect(juce::Graphics& g, juce::Rectangle<float> r, float corner, float thickness = 1.5f, float glowStrength = 1.0f)
    {
        g.setColour(OrionColors::amberGlow.withAlpha(0.11f * glowStrength));
        g.drawRoundedRectangle(r, corner, thickness * 7.5f);
        g.setColour(OrionColors::amberGlow.withAlpha(0.24f * glowStrength));
        g.drawRoundedRectangle(r, corner, thickness * 4.0f);
        g.setColour(OrionColors::amberCore.withAlpha(0.55f * glowStrength));
        g.drawRoundedRectangle(r, corner, thickness * 2.0f);
        g.setColour(OrionColors::amberBright.withAlpha(0.95f));
        g.drawRoundedRectangle(r, corner, thickness);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const bool isBigEncoder = slider.getProperties().getWithDefault("isBigEncoder", false);

        auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                             static_cast<float>(width), static_cast<float>(height));
        const float size = juce::jmin(bounds.getWidth(), bounds.getHeight());
        const auto centre = bounds.getCentre();

        if (isBigEncoder)
        {
            const float radius = size * 0.39f;
            auto ringRect = juce::Rectangle<float>(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

            // Glowing orange halo around the big encoder
            for (int pass = 4; pass >= 1; --pass)
            {
                const float exp = static_cast<float>(pass) * 2.2f;
                g.setColour(OrionColors::amberGlow.withAlpha(0.14f));
                g.drawEllipse(ringRect.expanded(exp), 3.0f);
            }
            g.setColour(OrionColors::amberBright.withAlpha(0.95f));
            g.drawEllipse(ringRect.expanded(1.2f), 2.0f);

            // Outer brushed metal bezel
            juce::ColourGradient rimGrad(juce::Colour(0xffc9c9cf), centre.x, centre.y - radius,
                                         juce::Colour(0xff424248), centre.x, centre.y + radius, false);
            g.setGradientFill(rimGrad);
            g.fillEllipse(ringRect);

            // Inner dark face
            const float innerR = radius * 0.87f;
            auto innerRect = juce::Rectangle<float>(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
            juce::ColourGradient faceGrad(juce::Colour(0xff232328), centre.x, centre.y - innerR,
                                          juce::Colour(0xff0d0d10), centre.x, centre.y + innerR, false);
            g.setGradientFill(faceGrad);
            g.fillEllipse(innerRect);

            g.setColour(juce::Colour(0xff050506));
            g.drawEllipse(innerRect, 1.2f);

            // Indicator notch/line
            const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
            const float pInner = innerR * 0.45f;
            const float pOuter = innerR * 0.90f;
            g.setColour(OrionColors::ivoryText);
            g.drawLine(centre.x + std::sin(angle) * pInner, centre.y - std::cos(angle) * pInner,
                       centre.x + std::sin(angle) * pOuter, centre.y - std::cos(angle) * pOuter, 2.2f);
            return;
        }

        // Standard knurled Orion Pro knob with radial ticks
        const float knobRadius = size * 0.33f;
        const float tickInnerR = knobRadius * 1.18f;
        const float tickOuterR = knobRadius * 1.40f;

        // Draw 11 crisp radial tick marks
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const bool isMajor = (i == 0 || i == 5 || i == 10);
            const float r1 = tickInnerR;
            const float r2 = isMajor ? tickOuterR * 1.04f : tickOuterR * 0.95f;
            g.setColour(OrionColors::tickGrey.withAlpha(isMajor ? 0.85f : 0.55f));
            g.drawLine(centre.x + std::sin(a) * r1, centre.y - std::cos(a) * r1,
                       centre.x + std::sin(a) * r2, centre.y - std::cos(a) * r2,
                       isMajor ? 1.35f : 1.0f);
        }

        // Drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(centre.x - knobRadius + 1.0f, centre.y - knobRadius + 3.0f, knobRadius * 2.0f, knobRadius * 2.0f);

        // Outer fluted/knurled ring
        auto knobRect = juce::Rectangle<float>(centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
        juce::ColourGradient outerGrad(juce::Colour(0xff3e3e44), centre.x, centre.y - knobRadius,
                                       juce::Colour(0xff101013), centre.x, centre.y + knobRadius, false);
        g.setGradientFill(outerGrad);
        g.fillEllipse(knobRect);

        // Subtle knurl notches around rim
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const int numFlutes = 18;
        for (int i = 0; i < numFlutes; ++i)
        {
            const float a = angle + static_cast<float>(i) * (juce::MathConstants<float>::twoPi / numFlutes);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.drawLine(centre.x + std::sin(a) * (knobRadius * 0.78f), centre.y - std::cos(a) * (knobRadius * 0.78f),
                       centre.x + std::sin(a) * (knobRadius * 0.97f), centre.y - std::cos(a) * (knobRadius * 0.97f), 1.0f);
        }

        // Inner glossy cap
        const float capR = knobRadius * 0.76f;
        auto capRect = juce::Rectangle<float>(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        juce::ColourGradient capGrad(juce::Colour(0xff2c2c32), centre.x - capR * 0.4f, centre.y - capR,
                                     juce::Colour(0xff121215), centre.x + capR * 0.4f, centre.y + capR, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(capRect);

        g.setColour(juce::Colour(0xff52525a).withAlpha(0.55f));
        g.drawEllipse(capRect, 0.9f);

        // White pointer line
        const float pStart = capR * 0.25f;
        const float pEnd   = knobRadius * 0.96f;
        g.setColour(OrionColors::ivoryText);
        g.drawLine(centre.x + std::sin(angle) * pStart, centre.y - std::cos(angle) * pStart,
                   centre.x + std::sin(angle) * pEnd, centre.y - std::cos(angle) * pEnd, 2.0f);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                          juce::Slider::SliderStyle /*style*/, juce::Slider& /*slider*/) override
    {
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float top = static_cast<float>(y) + 8.0f;
        const float bot = static_cast<float>(y + height) - 8.0f;
        const float trackH = bot - top;

        // Horizontal ladder ticks on both sides of the slot
        const int numTicks = 13;
        const float tickHalfW = juce::jmin(static_cast<float>(width) * 0.40f, 15.0f);
        for (int i = 0; i < numTicks; ++i)
        {
            const float ty = top + (static_cast<float>(i) / static_cast<float>(numTicks - 1)) * trackH;
            const bool major = (i == 0 || i == 6 || i == 12);
            g.setColour(OrionColors::tickGrey.withAlpha(major ? 0.55f : 0.35f));
            g.drawLine(cx - tickHalfW, ty, cx - 4.5f, ty, 1.0f);
            g.drawLine(cx + 4.5f, ty, cx + tickHalfW, ty, 1.0f);
        }

        // Recessed vertical track slot
        auto slotRect = juce::Rectangle<float>(cx - 2.5f, top - 2.0f, 5.0f, trackH + 4.0f);
        g.setColour(juce::Colour(0xff08080a));
        g.fillRoundedRectangle(slotRect, 2.2f);
        g.setColour(juce::Colour(0xff2e2e34));
        g.drawRoundedRectangle(slotRect, 2.2f, 0.8f);

        // Beveled metallic fader cap
        const float capW = juce::jmin(static_cast<float>(width) * 0.72f, 26.0f);
        const float capH = 14.0f;
        const float capY = juce::jlimit(top - capH * 0.5f, bot - capH * 0.5f, sliderPos - capH * 0.5f);
        auto capRect = juce::Rectangle<float>(cx - capW * 0.5f, capY, capW, capH);

        // Cap shadow
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillRoundedRectangle(capRect.translated(0.0f, 2.5f), 2.5f);

        // Cap body gradient
        juce::ColourGradient capGrad(juce::Colour(0xff4a4a52), cx, capRect.getY(),
                                     juce::Colour(0xff141418), cx, capRect.getBottom(), false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(capRect, 2.5f);

        g.setColour(juce::Colour(0xff09090b));
        g.drawRoundedRectangle(capRect, 2.5f, 1.0f);

        // Bright center horizontal indicator line on cap
        const float midY = capRect.getCentreY();
        g.setColour(OrionColors::ivoryText);
        g.drawLine(capRect.getX() + 2.5f, midY, capRect.getRight() - 2.5f, midY, 1.8f);
    }

private:
    juce::Typeface::Ptr blackletterTypeface;
};

// Interactive ribbed hardware Pitch / Mod wheel
class OrionWheel : public juce::Component
{
public:
    OrionWheel(bool springReturnToCenter, bool hasAmberGlow)
        : springReturn(springReturnToCenter), amberGlow(hasAmberGlow)
    {
    }

    void setValue(float newVal, juce::NotificationType notify = juce::dontSendNotification)
    {
        const float clamped = springReturn ? juce::jlimit(-1.0f, 1.0f, newVal)
                                           : juce::jlimit(0.0f, 1.0f, newVal);
        if (std::abs(value - clamped) > 0.0005f)
        {
            value = clamped;
            repaint();
            if (notify == juce::sendNotification && onValueChanged)
                onValueChanged(value);
        }
    }

    float getValue() const { return value; }

    std::function<void(float)> onValueChanged;
    std::function<void()> onDragStarted;
    std::function<void()> onDragEnded;

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(2.0f);
        const float w = r.getWidth();

        // Slot housing
        auto slot = r.reduced(w * 0.14f, 4.0f);
        if (amberGlow)
        {
            g.setColour(OrionColors::amberGlow.withAlpha(0.16f));
            g.fillRoundedRectangle(slot.expanded(4.0f), 7.0f);
            g.setColour(OrionColors::amberCore.withAlpha(0.45f));
            g.drawRoundedRectangle(slot.expanded(1.5f), 5.0f, 2.0f);
        }

        g.setColour(juce::Colour(0xff070709));
        g.fillRoundedRectangle(slot, 4.5f);
        g.setColour(amberGlow ? OrionColors::amberBright.withAlpha(0.75f) : juce::Colour(0xff2c2c32));
        g.drawRoundedRectangle(slot, 4.5f, 1.1f);

        // Ribbed cylinder wheel inside slot
        auto wheel = slot.reduced(3.5f, 5.0f);
        juce::ColourGradient cylGrad(juce::Colour(0xff0b0b0d), wheel.getX(), wheel.getY(),
                                     juce::Colour(0xff0b0b0d), wheel.getX(), wheel.getBottom(), false);
        cylGrad.addColour(0.20, juce::Colour(0xff2a2a30));
        cylGrad.addColour(0.50, juce::Colour(0xff42424a));
        cylGrad.addColour(0.80, juce::Colour(0xff222227));
        g.setGradientFill(cylGrad);
        g.fillRoundedRectangle(wheel, 3.0f);

        // Scrolling horizontal ribs
        const float normPos = springReturn ? (value * 0.5f + 0.5f) : value;
        const float ribOffset = (1.0f - normPos) * 28.0f;
        const float ribSpacing = 4.6f;

        g.saveState();
        g.reduceClipRegion(wheel.toNearestInt());

        for (float ry = wheel.getY() - 32.0f + std::fmod(ribOffset, ribSpacing);
             ry < wheel.getBottom() + 8.0f; ry += ribSpacing)
        {
            const float rel = (ry - wheel.getCentreY()) / (wheel.getHeight() * 0.5f);
            const float shade = juce::jlimit(0.15f, 1.0f, 1.0f - std::abs(rel) * 0.65f);
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.drawLine(wheel.getX(), ry, wheel.getRight(), ry, 1.4f);
            g.setColour(juce::Colours::white.withAlpha(0.18f * shade));
            g.drawLine(wheel.getX() + 1.5f, ry + 1.3f, wheel.getRight() - 1.5f, ry + 1.3f, 0.9f);
        }

        // Center bright notch on wheel indicating current position
        const float notchY = wheel.getBottom() - 8.0f - normPos * (wheel.getHeight() - 16.0f);
        g.setColour(amberGlow ? OrionColors::amberBright.withAlpha(0.85f) : OrionColors::ivoryText.withAlpha(0.75f));
        g.fillRoundedRectangle(wheel.getX() + 2.0f, notchY - 1.5f, wheel.getWidth() - 4.0f, 3.0f, 1.0f);

        g.restoreState();

        // Subtle inner edge frame
        g.setColour(juce::Colour(0xff050506));
        g.drawRoundedRectangle(wheel, 3.0f, 1.0f);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        dragStartY = e.position.y;
        dragStartVal = value;
        if (onDragStarted) onDragStarted();
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const float dy = dragStartY - e.position.y;
        const float sens = springReturn ? 75.0f : 110.0f;
        setValue(dragStartVal + dy / sens, juce::sendNotification);
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (springReturn)
            setValue(0.0f, juce::sendNotification);
        if (onDragEnded) onDragEnded();
    }

    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        setValue(0.0f, juce::sendNotification);
    }

private:
    bool springReturn = false;
    bool amberGlow = true;
    float value = 0.0f;
    float dragStartY = 0.0f;
    float dragStartVal = 0.0f;
};

// OLED Preset Display (< Preset 1 >) with temporary parameter readout
class OrionPresetDisplay : public juce::Component, private juce::Timer
{
public:
    OrionPresetDisplay() = default;

    void setPresetText(const juce::String& name)
    {
        presetName = name;
        if (!showingTemp)
            repaint();
    }

    void showTemporaryMessage(const juce::String& label, const juce::String& valStr)
    {
        tempTitle = label;
        tempValue = valStr;
        showingTemp = true;
        repaint();
        startTimer(1300);
    }

    std::function<void()> onPrevClicked;
    std::function<void()> onNextClicked;
    std::function<void()> onScreenClicked;

    void paint(juce::Graphics& g) override
    {
        auto outer = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(OrionColors::screenBg);
        g.fillRoundedRectangle(outer, 6.0f);

        OrionLookAndFeel::drawGlowingRoundedRect(g, outer, 6.0f, 1.3f, 0.85f);

        auto inner = outer.reduced(3.5f);
        g.setColour(OrionColors::amberCore.withAlpha(0.75f));
        g.drawRoundedRectangle(inner, 4.0f, 0.9f);

        // Left & Right Chevrons
        const float arrowW = 28.0f;
        auto leftZone = inner.removeFromLeft(arrowW);
        auto rightZone = inner.removeFromRight(arrowW);

        g.setColour(leftHover ? OrionColors::amberBright : OrionColors::ivoryText.withAlpha(0.88f));
        drawChevron(g, leftZone.getCentre(), -1.0f, 5.5f);

        g.setColour(rightHover ? OrionColors::amberBright : OrionColors::ivoryText.withAlpha(0.88f));
        drawChevron(g, rightZone.getCentre(), 1.0f, 5.5f);

        // Center text
        if (showingTemp)
        {
            auto topRect = inner.removeFromTop(inner.getHeight() * 0.48f);
            g.setColour(OrionColors::amberBright);
            g.setFont(juce::Font(juce::FontOptions(inner.getHeight() * 0.60f, juce::Font::bold)));
            g.drawFittedText(tempTitle, topRect.toNearestInt(), juce::Justification::centredBottom, 1);

            g.setColour(OrionColors::ivoryText);
            g.setFont(juce::Font(juce::FontOptions(inner.getHeight() * 0.72f, juce::Font::plain)));
            g.drawFittedText(tempValue, inner.toNearestInt(), juce::Justification::centredTop, 1);
        }
        else
        {
            g.setColour(OrionColors::ivoryText);
            g.setFont(juce::Font(juce::FontOptions(inner.getHeight() * 0.48f, juce::Font::plain)));
            g.drawFittedText(presetName, inner.toNearestInt(), juce::Justification::centred, 1);
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        const bool l = e.position.x < 34.0f;
        const bool r = e.position.x > getWidth() - 34.0f;
        if (l != leftHover || r != rightHover)
        {
            leftHover = l;
            rightHover = r;
            repaint();
        }
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        leftHover = false;
        rightHover = false;
        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.position.x < 34.0f)
        {
            if (onPrevClicked) onPrevClicked();
        }
        else if (e.position.x > getWidth() - 34.0f)
        {
            if (onNextClicked) onNextClicked();
        }
        else
        {
            if (onScreenClicked) onScreenClicked();
        }
    }

private:
    juce::String presetName { "Preset 1" };
    juce::String tempTitle, tempValue;
    bool showingTemp = false;
    bool leftHover = false;
    bool rightHover = false;

    void timerCallback() override
    {
        stopTimer();
        showingTemp = false;
        repaint();
    }

    static void drawChevron(juce::Graphics& g, juce::Point<float> c, float dir, float size)
    {
        juce::Path p;
        p.startNewSubPath(c.x - dir * size * 0.45f, c.y - size);
        p.lineTo(c.x + dir * size * 0.55f, c.y);
        p.lineTo(c.x - dir * size * 0.45f, c.y + size);
        g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

// Interactive 24-Key (C3 - B4) Ivory & Charcoal Keyboard matching the reference hardware
class OrionKeyboardComponent : public juce::Component, private juce::Timer
{
public:
    explicit OrionKeyboardComponent(juce::MidiKeyboardState& state)
        : keyboardState(state)
    {
        startTimerHz(30);
    }

    ~OrionKeyboardComponent() override { stopTimer(); }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Dark recessed keyboard well
        g.setColour(juce::Colour(0xff09090b));
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(juce::Colour(0xff383840));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.0f);

        auto keyArea = bounds.reduced(5.0f, 5.0f);
        const float whiteW = keyArea.getWidth() / 14.0f;
        const float whiteH = keyArea.getHeight();
        const float blackW = whiteW * 0.58f;
        const float blackH = whiteH * 0.58f;

        // White key MIDI offsets within 2 octaves starting at C3 (48)
        static constexpr int whiteOffsets[14] = { 0, 2, 4, 5, 7, 9, 11, 12, 14, 16, 17, 19, 21, 23 };
        for (int i = 0; i < 14; ++i)
        {
            const int note = baseNote + whiteOffsets[i];
            const bool down = isNoteActiveDisplay(note);

            auto kr = juce::Rectangle<float>(keyArea.getX() + static_cast<float>(i) * whiteW + 0.8f,
                                             keyArea.getY(),
                                             whiteW - 1.6f,
                                             whiteH);

            juce::Colour topCol = down ? juce::Colour(0xffffcfa0) : OrionColors::keyWhiteTop;
            juce::Colour botCol = down ? juce::Colour(0xffe09c5a) : OrionColors::keyWhiteBot;
            juce::ColourGradient wg(topCol, kr.getX(), kr.getY(), botCol, kr.getX(), kr.getBottom(), false);
            g.setGradientFill(wg);
            g.fillRoundedRectangle(kr, 3.0f);

            // Top inner shadow from housing
            g.setColour(juce::Colours::black.withAlpha(0.28f));
            g.fillRect(kr.getX(), kr.getY(), kr.getWidth(), 4.5f);

            g.setColour(juce::Colour(0xff141416));
            g.drawRoundedRectangle(kr, 3.0f, 0.9f);
        }

        // Black keys: C#, D#, F#, G#, A# across 2 octaves
        struct BlackKeySpec { float whiteIndex; int offset; };
        static constexpr BlackKeySpec blackSpecs[10] = {
            { 0.68f, 1 }, { 1.74f, 3 }, { 3.66f, 6 }, { 4.71f, 8 }, { 5.76f, 10 },
            { 7.68f, 13 }, { 8.74f, 15 }, { 10.66f, 18 }, { 11.71f, 20 }, { 12.76f, 22 }
        };

        for (const auto& bk : blackSpecs)
        {
            const int note = baseNote + bk.offset;
            const bool down = isNoteActiveDisplay(note);

            auto br = juce::Rectangle<float>(keyArea.getX() + bk.whiteIndex * whiteW,
                                             keyArea.getY(),
                                             blackW,
                                             blackH);

            // Key drop shadow
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.fillRoundedRectangle(br.translated(1.5f, 3.0f), 2.5f);

            juce::Colour topCol = down ? juce::Colour(0xff6b3b14) : OrionColors::keyBlackTop;
            juce::Colour botCol = down ? OrionColors::amberCore : OrionColors::keyBlackBot;
            juce::ColourGradient bg(topCol, br.getX(), br.getY(), botCol, br.getX(), br.getBottom(), false);
            g.setGradientFill(bg);
            g.fillRoundedRectangle(br, 2.5f);

            // Specular highlight bevel on black key
            g.setColour(juce::Colours::white.withAlpha(down ? 0.25f : 0.16f));
            g.fillRoundedRectangle(br.reduced(2.5f, 3.0f).withHeight(blackH - 12.0f), 1.5f);

            g.setColour(juce::Colour(0xff060608));
            g.drawRoundedRectangle(br, 2.5f, 1.0f);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const int note = hitTestNote(e.position);
        if (note >= 0)
        {
            mouseHeldNote = note;
            keyboardState.noteOn(1, note, 0.9f);
            repaint();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const int note = hitTestNote(e.position);
        if (note != mouseHeldNote)
        {
            if (mouseHeldNote >= 0)
                keyboardState.noteOff(1, mouseHeldNote, 0.0f);
            mouseHeldNote = note;
            if (mouseHeldNote >= 0)
                keyboardState.noteOn(1, mouseHeldNote, 0.9f);
            repaint();
        }
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (mouseHeldNote >= 0)
        {
            keyboardState.noteOff(1, mouseHeldNote, 0.0f);
            mouseHeldNote = -1;
            repaint();
        }
    }

private:
    juce::MidiKeyboardState& keyboardState;
    static constexpr int baseNote = 48; // C3..B4 (24 keys)
    int mouseHeldNote = -1;

    void timerCallback() override
    {
        repaint();
    }

    bool isNoteActiveDisplay(int note) const
    {
        if (keyboardState.isNoteOnForChannels(0xffff, note))
            return true;

        // Only octave-wrap notes played outside the visible C3..B4 range
        const int pitchClass = note % 12;
        for (int n = pitchClass; n <= 127; n += 12)
        {
            if ((n < baseNote || n >= baseNote + 24) && keyboardState.isNoteOnForChannels(0xffff, n))
                return true;
        }
        return false;
    }

    int hitTestNote(juce::Point<float> p) const
    {
        auto keyArea = getLocalBounds().toFloat().reduced(5.0f, 5.0f);
        if (!keyArea.contains(p))
            return -1;

        const float whiteW = keyArea.getWidth() / 14.0f;
        const float whiteH = keyArea.getHeight();
        const float blackW = whiteW * 0.58f;
        const float blackH = whiteH * 0.58f;

        struct BlackKeySpec { float whiteIndex; int offset; };
        static constexpr BlackKeySpec blackSpecs[10] = {
            { 0.68f, 1 }, { 1.74f, 3 }, { 3.66f, 6 }, { 4.71f, 8 }, { 5.76f, 10 },
            { 7.68f, 13 }, { 8.74f, 15 }, { 10.66f, 18 }, { 11.71f, 20 }, { 12.76f, 22 }
        };

        for (const auto& bk : blackSpecs)
        {
            auto br = juce::Rectangle<float>(keyArea.getX() + bk.whiteIndex * whiteW,
                                             keyArea.getY(), blackW, blackH);
            if (br.contains(p))
                return baseNote + bk.offset;
        }

        static constexpr int whiteOffsets[14] = { 0, 2, 4, 5, 7, 9, 11, 12, 14, 16, 17, 19, 21, 23 };
        const int idx = juce::jlimit(0, 13, static_cast<int>((p.x - keyArea.getX()) / whiteW));
        return baseNote + whiteOffsets[idx];
    }
};
