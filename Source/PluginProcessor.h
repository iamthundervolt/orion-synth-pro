#pragma once

#include <JuceHeader.h>
#include "Parameters.h"
#include "SynthVoice.h"
#include "Effects.h"

class OrionProAudioProcessor : public juce::AudioProcessor
{
public:
    OrionProAudioProcessor();
    ~OrionProAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    void loadPreset(int index);
    int getCurrentPresetIndex() const { return currentPresetIndex.load(); }
    juce::String getCurrentPresetName() const;
    std::atomic<bool> isLoadingPreset{ false };

    // Live MIDI CC visual mirrors
    std::atomic<float> externalModWheel{ -1.0f };
    std::atomic<float> externalAuxWheel{ -1.0f };

private:
    juce::Synthesiser synth;
    OrionVoiceParams voiceParams;
    OrionEffectsRack effectsRack;

    std::atomic<int> currentPresetIndex{ 0 };

    // Cached atomic parameter pointers
    std::atomic<float>* pOsc1 = nullptr;
    std::atomic<float>* pOsc2 = nullptr;
    std::atomic<float>* pOsc3 = nullptr;
    std::atomic<float>* pNoise = nullptr;
    std::atomic<float>* pFm = nullptr;

    std::atomic<float>* pFader1 = nullptr;
    std::atomic<float>* pFader2 = nullptr;
    std::atomic<float>* pFader3 = nullptr;
    std::atomic<float>* pFader4 = nullptr;

    std::atomic<float>* pMixer = nullptr;
    std::atomic<float>* pGain = nullptr;
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pChorus = nullptr;

    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pDecay = nullptr;
    std::atomic<float>* pSustain = nullptr;
    std::atomic<float>* pRelease = nullptr;

    std::atomic<float>* pLfoAmount = nullptr;
    std::atomic<float>* pReverb = nullptr;
    std::atomic<float>* pDelay = nullptr;

    std::atomic<float>* pCutoff = nullptr;
    std::atomic<float>* pResonance = nullptr;
    std::atomic<float>* pLfoRate = nullptr;
    std::atomic<float>* pDucking = nullptr;

    std::atomic<float>* pPitchWheel = nullptr;
    std::atomic<float>* pModWheel = nullptr;
    std::atomic<float>* pAuxWheel = nullptr;

    void setParamNormalized(const char* paramID, float rawValue);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrionProAudioProcessor)
};
