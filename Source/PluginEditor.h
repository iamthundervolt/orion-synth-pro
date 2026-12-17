#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "OrionLookAndFeel.h"
#include <array>
#include <vector>

class OrionProAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer,
                                     private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit OrionProAudioProcessorEditor(OrionProAudioProcessor&);
    ~OrionProAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;

private:
    OrionProAudioProcessor& processor;
    OrionLookAndFeel lnf;

    OrionPresetDisplay presetDisplay;
    juce::Slider presetEncoder;

    // 24 rotary/fader sliders
    juce::Slider osc1Slider, osc2Slider, osc3Slider, noiseSlider, fmSlider;
    juce::Slider fader1Slider, fader2Slider, fader3Slider, fader4Slider;
    juce::Slider mixerSlider, gainSlider, driveSlider, chorusSlider;
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;
    juce::Slider lfoAmtSlider, reverbSlider, delaySlider;
    juce::Slider cutoffSlider, resonanceSlider, lfoRateSlider, duckingSlider;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<Attachment>> attachments;

    OrionWheel pitchWheel { true, true };
    OrionWheel modWheel   { false, true };
    OrionWheel auxWheel   { false, false };

    OrionKeyboardComponent keyboard;

    struct LabelSpec
    {
        juce::Rectangle<float> normBounds;
        juce::String text;
        juce::Colour colour;
        float fontScale = 1.0f;
    };
    std::vector<LabelSpec> labels;

    int lastEncoderStep = 0;
    bool suppressEncoderPresetJump = false;

    // Computer QWERTY keyboard note tracking
    std::array<bool, 128> qwertyNoteDown{};

    void setupRotary(juce::Slider& s, const char* paramID);
    void setupFader(juce::Slider& s, const char* paramID);
    void setupLabels();
    void openPresetMenu();
    void stepPreset(int delta);
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrionProAudioProcessorEditor)
};
