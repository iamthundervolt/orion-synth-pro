#include "PluginEditor.h"

namespace
{
    struct QwertyMapping { int keyCode; int midiNote; };
    static constexpr QwertyMapping qwertyMap[] = {
        { 'Z', 48 }, { 'S', 49 }, { 'X', 50 }, { 'D', 51 }, { 'C', 52 }, { 'V', 53 },
        { 'G', 54 }, { 'B', 55 }, { 'H', 56 }, { 'N', 57 }, { 'J', 58 }, { 'M', 59 },
        { 'Q', 60 }, { '2', 61 }, { 'W', 62 }, { '3', 63 }, { 'E', 64 }, { 'R', 65 },
        { '5', 66 }, { 'T', 67 }, { '6', 68 }, { 'Y', 69 }, { '7', 70 }, { 'U', 71 }
    };
}

OrionProAudioProcessorEditor::OrionProAudioProcessorEditor(OrionProAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      keyboard(p.keyboardState)
{
    setLookAndFeel(&lnf);
    setWantsKeyboardFocus(true);

    // Preset Display & Large Encoder
    addAndMakeVisible(presetDisplay);
    presetDisplay.setPresetText(processor.getCurrentPresetName());
    presetDisplay.onPrevClicked = [this]() { stepPreset(-1); };
    presetDisplay.onNextClicked = [this]() { stepPreset(1); };
    presetDisplay.onScreenClicked = [this]() { openPresetMenu(); };

    presetEncoder.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    presetEncoder.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    presetEncoder.setWantsKeyboardFocus(false);
    presetEncoder.setRange(0.0, 15.0, 1.0);
    presetEncoder.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                      juce::MathConstants<float>::pi * 2.75f, true);
    presetEncoder.getProperties().set("isBigEncoder", true);
    presetEncoder.setValue(processor.getCurrentPresetIndex(), juce::dontSendNotification);
    lastEncoderStep = processor.getCurrentPresetIndex();
    presetEncoder.onValueChange = [this]()
    {
        if (suppressEncoderPresetJump) return;
        const int idx = juce::roundToInt(presetEncoder.getValue());
        if (idx != processor.getCurrentPresetIndex())
        {
            processor.loadPreset(idx);
            presetDisplay.setPresetText(processor.getCurrentPresetName());
        }
    };
    addAndMakeVisible(presetEncoder);

    // Oscillator row (5 knobs)
    setupRotary(osc1Slider,  OrionParams::osc1);
    setupRotary(osc2Slider,  OrionParams::osc2);
    setupRotary(osc3Slider,  OrionParams::osc3);
    setupRotary(noiseSlider, OrionParams::noise);
    setupRotary(fmSlider,    OrionParams::fm);

    // 4 Faders
    setupFader(fader1Slider, OrionParams::fader1);
    setupFader(fader2Slider, OrionParams::fader2);
    setupFader(fader3Slider, OrionParams::fader3);
    setupFader(fader4Slider, OrionParams::fader4);

    // 2x2 Mixer/Gain/Drive/Chorus knobs
    setupRotary(mixerSlider,  OrionParams::mixer);
    setupRotary(gainSlider,   OrionParams::gain);
    setupRotary(driveSlider,  OrionParams::drive);
    setupRotary(chorusSlider, OrionParams::chorus);

    // 7-knob ADSR + FX row
    setupRotary(attackSlider,  OrionParams::attack);
    setupRotary(decaySlider,   OrionParams::decay);
    setupRotary(sustainSlider, OrionParams::sustain);
    setupRotary(releaseSlider, OrionParams::release);
    setupRotary(lfoAmtSlider,  OrionParams::lfoAmount);
    setupRotary(reverbSlider,  OrionParams::reverb);
    setupRotary(delaySlider,   OrionParams::delay);

    // 4 Lower-Middle section knobs
    setupRotary(cutoffSlider,    OrionParams::cutoff);
    setupRotary(resonanceSlider, OrionParams::resonance);
    setupRotary(lfoRateSlider,   OrionParams::lfoRate);
    setupRotary(duckingSlider,   OrionParams::ducking);

    // 3 Hardware Wheels
    addAndMakeVisible(pitchWheel);
    addAndMakeVisible(modWheel);
    addAndMakeVisible(auxWheel);

    pitchWheel.setValue(processor.apvts.getRawParameterValue(OrionParams::pitchWheel)->load());
    modWheel.setValue(processor.apvts.getRawParameterValue(OrionParams::modWheel)->load());
    auxWheel.setValue(processor.apvts.getRawParameterValue(OrionParams::auxWheel)->load());

    auto bindWheel = [this](OrionWheel& w, const char* paramID)
    {
        w.onDragStarted = [this, paramID]()
        {
            if (auto* param = processor.apvts.getParameter(paramID))
                param->beginChangeGesture();
        };
        w.onDragEnded = [this, paramID]()
        {
            if (auto* param = processor.apvts.getParameter(paramID))
                param->endChangeGesture();
        };
        w.onValueChanged = [this, paramID](float val)
        {
            if (auto* param = processor.apvts.getParameter(paramID))
                param->setValueNotifyingHost(param->convertTo0to1(val));
        };
    };
    bindWheel(pitchWheel, OrionParams::pitchWheel);
    bindWheel(modWheel,   OrionParams::modWheel);
    bindWheel(auxWheel,   OrionParams::auxWheel);

    // 24-Key Keyboard
    addAndMakeVisible(keyboard);

    // Listen to parameter changes for OLED parameter feedback
    for (auto* param : processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
            processor.apvts.addParameterListener(ranged->getParameterID(), this);
    }

    setupLabels();

    setResizable(true, true);
    setResizeLimits(720, 480, 1920, 1279);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio(1024.0 / 682.0);
    setSize(1050, 700);

    startTimerHz(24);
}

OrionProAudioProcessorEditor::~OrionProAudioProcessorEditor()
{
    stopTimer();
    for (auto* param : processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
            processor.apvts.removeParameterListener(ranged->getParameterID(), this);
    }
    setLookAndFeel(nullptr);
}

void OrionProAudioProcessorEditor::setupRotary(juce::Slider& s, const char* paramID)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setWantsKeyboardFocus(false);
    s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                          juce::MathConstants<float>::pi * 2.75f, true);
    addAndMakeVisible(s);
    attachments.push_back(std::make_unique<Attachment>(processor.apvts, paramID, s));
}

void OrionProAudioProcessorEditor::setupFader(juce::Slider& s, const char* paramID)
{
    s.setSliderStyle(juce::Slider::LinearVertical);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setWantsKeyboardFocus(false);
    addAndMakeVisible(s);
    attachments.push_back(std::make_unique<Attachment>(processor.apvts, paramID, s));
}

void OrionProAudioProcessorEditor::setupLabels()
{
    labels.clear();
    auto addLbl = [this](float x, float y, float w, float h, const char* txt, juce::Colour col, float scale = 1.0f)
    {
        labels.push_back({ { x, y, w, h }, txt, col, scale });
    };

    const auto white = OrionColors::labelWhite;
    const auto amber = OrionColors::amberBright;

    // 5 OSC labels
    const char* oscNames[5] = { "OSC 1", "OSC 2", "OSC 3", "NOISE", "FM" };
    const float oscStart = 0.072f;
    const float oscW = 0.080f;
    for (int i = 0; i < 5; ++i)
        addLbl(oscStart + static_cast<float>(i) * oscW, 0.495f, oscW, 0.032f, oscNames[i], white, 0.92f);

    // OSCILLATOR section header
    addLbl(0.072f, 0.556f, 0.400f, 0.035f, "OSCILLATOR", amber, 1.06f);

    // Wheel labels
    addLbl(0.078f, 0.870f, 0.074f, 0.032f, "PITCH", white, 0.92f);
    addLbl(0.155f, 0.870f, 0.142f, 0.032f, "MODULATION", white, 0.92f);

    // Fader digits 1..4
    const char* faderDigits[4] = { "1", "2", "3", "4" };
    for (int i = 0; i < 4; ++i)
        addLbl(0.514f + static_cast<float>(i) * 0.065f, 0.278f, 0.065f, 0.032f, faderDigits[i], amber, 1.05f);

    // MIXER / GAIN labels (between top and bottom 2x2 knobs)
    addLbl(0.790f, 0.163f, 0.074f, 0.028f, "MIXER", white, 0.90f);
    addLbl(0.866f, 0.163f, 0.074f, 0.028f, "GAIN", white, 0.90f);

    // 7-knob ADSR + FX labels
    const char* midNames[7] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "LFO", "REVERB", "DELAY" };
    const float midStart = 0.511f;
    const float midStep  = 0.0615f;
    for (int i = 0; i < 7; ++i)
    {
        const float extra = (i >= 4) ? 0.008f : 0.0f;
        addLbl(midStart + static_cast<float>(i) * midStep + extra, 0.412f, midStep, 0.028f, midNames[i], white, 0.84f);
    }

    // 4 Lower-Middle section headers (amber) & footers (white)
    const char* botHeaders[4] = { "FILTER", "ENVELOPE", "LFO", "DUCKING" };
    const char* botFooters[4] = { "CUTOFF", "RESONANCE", "RATE", "AMOUNT" };
    for (int i = 0; i < 4; ++i)
    {
        const float colX = 0.514f + static_cast<float>(i) * 0.107f;
        addLbl(colX, 0.474f, 0.105f, 0.032f, botHeaders[i], amber, 1.00f);
        addLbl(colX, 0.608f, 0.105f, 0.030f, botFooters[i], white, 0.90f);
    }
}

void OrionProAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float W = static_cast<float>(getWidth());
    const float H = static_cast<float>(getHeight());
    auto full = getLocalBounds().toFloat();

    // 1. Outer hardware bezel
    g.setColour(OrionColors::outerBezel);
    g.fillRect(full);

    auto chassis = full.reduced(W * 0.028f, H * 0.040f);
    juce::ColourGradient chassisGrad(OrionColors::bgTop, 0.0f, chassis.getY(),
                                     OrionColors::bgBottom, 0.0f, chassis.getBottom(), false);
    g.setGradientFill(chassisGrad);
    g.fillRoundedRectangle(chassis, 14.0f);

    // Subtle matte grain texture
    g.setColour(juce::Colours::white.withAlpha(0.015f));
    for (float y = chassis.getY(); y < chassis.getBottom(); y += 3.0f)
        g.drawHorizontalLine(static_cast<int>(y), chassis.getX() + 4.0f, chassis.getRight() - 4.0f);

    // Outer double bevel + warm amber LED perimeter rim glow
    g.setColour(juce::Colour(0xff2a2a30));
    g.drawRoundedRectangle(chassis.expanded(4.0f), 17.0f, 1.5f);
    OrionLookAndFeel::drawGlowingRoundedRect(g, chassis, 14.0f, 1.8f, 1.15f);

    auto innerBevel = chassis.reduced(W * 0.008f, H * 0.011f);
    g.setColour(juce::Colour(0xff2c2c32).withAlpha(0.75f));
    g.drawRoundedRectangle(innerBevel, 11.0f, 1.0f);

    // 2. "Orion Pro" Blackletter Logo
    auto logoRect = juce::Rectangle<float>(W * 0.080f, H * 0.068f, W * 0.34f, H * 0.115f);
    g.setColour(OrionColors::ivoryText);
    g.setFont(lnf.getLogoFont(H * 0.088f));
    g.drawFittedText("Orion Pro", logoRect.toNearestInt(), juce::Justification::centredLeft, 1);

    // 3. Preset Module Housing Bezel
    auto modBox = juce::Rectangle<float>(W * 0.080f, H * 0.190f, W * 0.398f, H * 0.172f);
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillRoundedRectangle(modBox.translated(0.0f, 3.0f), 10.0f);
    juce::ColourGradient modGrad(juce::Colour(0xff242429), 0.0f, modBox.getY(),
                                 juce::Colour(0xff141418), 0.0f, modBox.getBottom(), false);
    g.setGradientFill(modGrad);
    g.fillRoundedRectangle(modBox, 10.0f);
    g.setColour(juce::Colour(0xff3e3e46));
    g.drawRoundedRectangle(modBox, 10.0f, 1.1f);

    // 4. Glowing Amber Panel Dividers
    // Vertical center divider (stops above keyboard level)
    OrionLookAndFeel::drawGlowingLine(g, { W * 0.494f, H * 0.072f, W * 0.494f, H * 0.652f }, 1.4f, 0.85f);

    // Left horizontal divider below OSC 1..FM
    OrionLookAndFeel::drawGlowingLine(g, { W * 0.076f, H * 0.544f, W * 0.474f, H * 0.544f }, 1.3f, 0.80f);

    // Right horizontal divider below ATTACK..DELAY
    OrionLookAndFeel::drawGlowingLine(g, { W * 0.512f, H * 0.456f, W * 0.942f, H * 0.456f }, 1.3f, 0.80f);

    // Subtle vertical separator between RELEASE and LFO in the 7-knob row
    g.setColour(OrionColors::tickGrey.withAlpha(0.45f));
    g.drawLine(W * 0.760f, H * 0.330f, W * 0.760f, H * 0.435f, 1.0f);

    // 5. All Panel Text Labels
    for (const auto& lbl : labels)
    {
        auto r = juce::Rectangle<float>(lbl.normBounds.getX() * W,
                                        lbl.normBounds.getY() * H,
                                        lbl.normBounds.getWidth() * W,
                                        lbl.normBounds.getHeight() * H);
        g.setColour(lbl.colour);
        g.setFont(juce::Font(juce::FontOptions(H * 0.0205f * lbl.fontScale, juce::Font::plain)));
        g.drawFittedText(lbl.text, r.toNearestInt(), juce::Justification::centred, 1);
    }
}

void OrionProAudioProcessorEditor::resized()
{
    const float W = static_cast<float>(getWidth());
    const float H = static_cast<float>(getHeight());

    auto normRect = [W, H](float x, float y, float w, float h)
    {
        return juce::Rectangle<int>(juce::roundToInt(x * W), juce::roundToInt(y * H),
                                    juce::roundToInt(w * W), juce::roundToInt(h * H));
    };

    // Preset Display & Large Encoder
    presetDisplay.setBounds(normRect(0.095f, 0.214f, 0.270f, 0.124f));
    presetEncoder.setBounds(normRect(0.376f, 0.200f, 0.096f, 0.152f));

    // 5 Oscillator knobs
    juce::Slider* oscSliders[5] = { &osc1Slider, &osc2Slider, &osc3Slider, &noiseSlider, &fmSlider };
    for (int i = 0; i < 5; ++i)
        oscSliders[i]->setBounds(normRect(0.072f + static_cast<float>(i) * 0.080f, 0.390f, 0.080f, 0.105f));

    // 3 Ribbed Wheels
    pitchWheel.setBounds(normRect(0.086f, 0.608f, 0.058f, 0.254f));
    modWheel.setBounds  (normRect(0.159f, 0.608f, 0.058f, 0.254f));
    auxWheel.setBounds  (normRect(0.232f, 0.608f, 0.058f, 0.254f));

    // 4 Faders
    juce::Slider* faders[4] = { &fader1Slider, &fader2Slider, &fader3Slider, &fader4Slider };
    for (int i = 0; i < 4; ++i)
        faders[i]->setBounds(normRect(0.514f + static_cast<float>(i) * 0.065f, 0.066f, 0.065f, 0.210f));

    // 2x2 Mixer / Gain / Drive / Chorus knobs
    mixerSlider.setBounds (normRect(0.790f, 0.068f, 0.074f, 0.096f));
    gainSlider.setBounds  (normRect(0.866f, 0.068f, 0.074f, 0.096f));
    driveSlider.setBounds (normRect(0.790f, 0.194f, 0.074f, 0.096f));
    chorusSlider.setBounds(normRect(0.866f, 0.194f, 0.074f, 0.096f));

    // 7 small ADSR + FX knobs
    juce::Slider* midSliders[7] = {
        &attackSlider, &decaySlider, &sustainSlider, &releaseSlider,
        &lfoAmtSlider, &reverbSlider, &delaySlider
    };
    const float midStart = 0.511f;
    const float midStep  = 0.0615f;
    for (int i = 0; i < 7; ++i)
    {
        const float extra = (i >= 4) ? 0.008f : 0.0f;
        midSliders[i]->setBounds(normRect(midStart + static_cast<float>(i) * midStep + extra, 0.326f, midStep, 0.086f));
    }

    // 4 Lower-Middle section knobs
    juce::Slider* botSliders[4] = { &cutoffSlider, &resonanceSlider, &lfoRateSlider, &duckingSlider };
    for (int i = 0; i < 4; ++i)
        botSliders[i]->setBounds(normRect(0.514f + static_cast<float>(i) * 0.107f, 0.506f, 0.105f, 0.102f));

    // 24-Key Keyboard
    keyboard.setBounds(normRect(0.312f, 0.678f, 0.630f, 0.244f));
}

void OrionProAudioProcessorEditor::stepPreset(int delta)
{
    const int total = processor.getNumPrograms();
    int next = (processor.getCurrentPresetIndex() + delta) % total;
    if (next < 0) next += total;
    processor.loadPreset(next);
    presetDisplay.setPresetText(processor.getCurrentPresetName());

    suppressEncoderPresetJump = true;
    presetEncoder.setValue(next, juce::dontSendNotification);
    suppressEncoderPresetJump = false;
}

void OrionProAudioProcessorEditor::openPresetMenu()
{
    juce::PopupMenu menu;
    const int current = processor.getCurrentPresetIndex();
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        menu.addItem(i + 1, processor.getProgramName(i), true, i == current);

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetDisplay),
                       [this](int result)
                       {
                           if (result > 0)
                           {
                               const int idx = result - 1;
                               processor.loadPreset(idx);
                               presetDisplay.setPresetText(processor.getCurrentPresetName());
                               suppressEncoderPresetJump = true;
                               presetEncoder.setValue(idx, juce::dontSendNotification);
                               suppressEncoderPresetJump = false;
                           }
                       });
}

void OrionProAudioProcessorEditor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (processor.isLoadingPreset.load())
        return;

    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<OrionProAudioProcessorEditor>(this),
                                     parameterID, newValue]()
    {
        if (safeThis == nullptr) return;
        const auto label = OrionParams::getDisplayLabel(parameterID);
        juce::String valStr;

        if (parameterID == OrionParams::cutoff)
            valStr = juce::String(juce::roundToInt(newValue)) + " Hz";
        else if (parameterID == OrionParams::lfoRate)
            valStr = juce::String(newValue, 2) + " Hz";
        else if (parameterID == OrionParams::attack || parameterID == OrionParams::decay || parameterID == OrionParams::release)
            valStr = (newValue < 1.0f) ? juce::String(juce::roundToInt(newValue * 1000.0f)) + " ms"
                                       : juce::String(newValue, 2) + " s";
        else if (parameterID == OrionParams::pitchWheel)
            valStr = juce::String(newValue * 2.0f, 2) + " st";
        else
            valStr = juce::String(juce::roundToInt(newValue * 100.0f)) + "%";

        safeThis->presetDisplay.showTemporaryMessage(label, valStr);
    });
}

void OrionProAudioProcessorEditor::timerCallback()
{
    // Sync OLED preset name if host changed program externally
    const int cur = processor.getCurrentPresetIndex();
    if (juce::roundToInt(presetEncoder.getValue()) != cur)
    {
        suppressEncoderPresetJump = true;
        presetEncoder.setValue(cur, juce::dontSendNotification);
        suppressEncoderPresetJump = false;
        presetDisplay.setPresetText(processor.getCurrentPresetName());
    }

    // Mirror external MIDI CC1 / CC11 onto wheels
    const float extMod = processor.externalModWheel.exchange(-1.0f);
    if (extMod >= 0.0f)
    {
        modWheel.setValue(extMod, juce::dontSendNotification);
        if (auto* p = processor.apvts.getParameter(OrionParams::modWheel))
            p->setValueNotifyingHost(extMod);
    }

    const float extAux = processor.externalAuxWheel.exchange(-1.0f);
    if (extAux >= 0.0f)
    {
        auxWheel.setValue(extAux, juce::dontSendNotification);
        if (auto* p = processor.apvts.getParameter(OrionParams::auxWheel))
            p->setValueNotifyingHost(extAux);
    }
}

void OrionProAudioProcessorEditor::visibilityChanged()
{
    if (isShowing())
        grabKeyboardFocus();
}

void OrionProAudioProcessorEditor::mouseDown(const juce::MouseEvent&)
{
    grabKeyboardFocus();
}

bool OrionProAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    const int code = juce::CharacterFunctions::toUpperCase(key.getKeyCode());
    for (const auto& m : qwertyMap)
    {
        if (m.keyCode == code)
        {
            if (!qwertyNoteDown[static_cast<size_t>(m.midiNote)])
            {
                qwertyNoteDown[static_cast<size_t>(m.midiNote)] = true;
                processor.keyboardState.noteOn(1, m.midiNote, 0.88f);
            }
            return true;
        }
    }
    return false;
}

bool OrionProAudioProcessorEditor::keyStateChanged(bool)
{
    bool handled = false;
    for (const auto& m : qwertyMap)
    {
        const bool isDown = juce::KeyPress::isKeyCurrentlyDown(m.keyCode);
        auto& wasDown = qwertyNoteDown[static_cast<size_t>(m.midiNote)];
        if (wasDown && !isDown)
        {
            wasDown = false;
            processor.keyboardState.noteOff(1, m.midiNote, 0.0f);
            handled = true;
        }
    }
    return handled;
}
