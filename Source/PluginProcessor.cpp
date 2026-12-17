#include "PluginProcessor.h"
#include "PluginEditor.h"

OrionProAudioProcessor::OrionProAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "ORION_PRO_STATE", OrionParams::createParameterLayout())
{
    for (int i = 0; i < 16; ++i)
    {
        auto* voice = new OrionVoice();
        voice->setVoiceParams(&voiceParams);
        synth.addVoice(voice);
    }
    synth.addSound(new OrionSound());

    pOsc1      = apvts.getRawParameterValue(OrionParams::osc1);
    pOsc2      = apvts.getRawParameterValue(OrionParams::osc2);
    pOsc3      = apvts.getRawParameterValue(OrionParams::osc3);
    pNoise     = apvts.getRawParameterValue(OrionParams::noise);
    pFm        = apvts.getRawParameterValue(OrionParams::fm);

    pFader1    = apvts.getRawParameterValue(OrionParams::fader1);
    pFader2    = apvts.getRawParameterValue(OrionParams::fader2);
    pFader3    = apvts.getRawParameterValue(OrionParams::fader3);
    pFader4    = apvts.getRawParameterValue(OrionParams::fader4);

    pMixer     = apvts.getRawParameterValue(OrionParams::mixer);
    pGain      = apvts.getRawParameterValue(OrionParams::gain);
    pDrive     = apvts.getRawParameterValue(OrionParams::drive);
    pChorus    = apvts.getRawParameterValue(OrionParams::chorus);

    pAttack    = apvts.getRawParameterValue(OrionParams::attack);
    pDecay     = apvts.getRawParameterValue(OrionParams::decay);
    pSustain   = apvts.getRawParameterValue(OrionParams::sustain);
    pRelease   = apvts.getRawParameterValue(OrionParams::release);

    pLfoAmount = apvts.getRawParameterValue(OrionParams::lfoAmount);
    pReverb    = apvts.getRawParameterValue(OrionParams::reverb);
    pDelay     = apvts.getRawParameterValue(OrionParams::delay);

    pCutoff    = apvts.getRawParameterValue(OrionParams::cutoff);
    pResonance = apvts.getRawParameterValue(OrionParams::resonance);
    pLfoRate   = apvts.getRawParameterValue(OrionParams::lfoRate);
    pDucking   = apvts.getRawParameterValue(OrionParams::ducking);

    pPitchWheel = apvts.getRawParameterValue(OrionParams::pitchWheel);
    pModWheel   = apvts.getRawParameterValue(OrionParams::modWheel);
    pAuxWheel   = apvts.getRawParameterValue(OrionParams::auxWheel);

    loadPreset(0);
}

void OrionProAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* v = dynamic_cast<OrionVoice*>(synth.getVoice(i)))
            v->prepare(sampleRate, samplesPerBlock);
    }
    effectsRack.prepare(sampleRate, samplesPerBlock);
}

void OrionProAudioProcessor::releaseResources()
{
}

bool OrionProAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

void OrionProAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();

    // Inspect incoming MIDI CCs (Mod Wheel CC1, Expression CC11)
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isController())
        {
            if (msg.getControllerNumber() == 1)
                externalModWheel.store(static_cast<float>(msg.getControllerValue()) / 127.0f);
            else if (msg.getControllerNumber() == 11)
                externalAuxWheel.store(static_cast<float>(msg.getControllerValue()) / 127.0f);
        }
    }

    // Merge on-screen keyboard events + highlight incoming DAW MIDI notes
    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    // Update voice parameter snapshot
    voiceParams.osc1      = pOsc1->load();
    voiceParams.osc2      = pOsc2->load();
    voiceParams.osc3      = pOsc3->load();
    voiceParams.noise     = pNoise->load();
    voiceParams.fm        = pFm->load();
    voiceParams.fader1    = pFader1->load();
    voiceParams.fader2    = pFader2->load();
    voiceParams.fader3    = pFader3->load();
    voiceParams.fader4    = pFader4->load();
    voiceParams.mixer     = pMixer->load();
    voiceParams.attack    = pAttack->load();
    voiceParams.decay     = pDecay->load();
    voiceParams.sustain   = pSustain->load();
    voiceParams.release   = pRelease->load();
    voiceParams.lfoAmount = pLfoAmount->load();
    voiceParams.lfoRate   = pLfoRate->load();
    voiceParams.cutoff    = pCutoff->load();
    voiceParams.resonance = pResonance->load();
    voiceParams.pitchWheel = pPitchWheel->load();
    voiceParams.modWheel   = pModWheel->load();
    voiceParams.auxWheel   = pAuxWheel->load();

    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());

    // Fetch DAW host tempo/PPQ if available
    OrionEffectsRack::Params fxParams;
    fxParams.drive   = pDrive->load();
    fxParams.chorus  = pChorus->load();
    fxParams.ducking = pDucking->load();
    fxParams.delay   = pDelay->load();
    fxParams.reverb  = pReverb->load();
    fxParams.gain    = pGain->load();

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
                fxParams.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition())
                fxParams.ppqPosition = *ppq;
            fxParams.isPlaying = pos->getIsPlaying();
        }
    }

    effectsRack.process(buffer, fxParams);
}

int OrionProAudioProcessor::getNumPrograms()
{
    return static_cast<int>(OrionParams::getFactoryPresets().size());
}

int OrionProAudioProcessor::getCurrentProgram()
{
    return currentPresetIndex.load();
}

void OrionProAudioProcessor::setCurrentProgram(int index)
{
    loadPreset(index);
}

const juce::String OrionProAudioProcessor::getProgramName(int index)
{
    const auto& presets = OrionParams::getFactoryPresets();
    const int safeIdx = juce::jlimit(0, static_cast<int>(presets.size()) - 1, index);
    return presets[static_cast<size_t>(safeIdx)].name;
}

void OrionProAudioProcessor::changeProgramName(int, const juce::String&) {}

juce::String OrionProAudioProcessor::getCurrentPresetName() const
{
    const auto& presets = OrionParams::getFactoryPresets();
    const int safeIdx = juce::jlimit(0, static_cast<int>(presets.size()) - 1, currentPresetIndex.load());
    return presets[static_cast<size_t>(safeIdx)].name;
}

void OrionProAudioProcessor::setParamNormalized(const char* paramID, float rawValue)
{
    if (auto* param = apvts.getParameter(paramID))
    {
        const float norm = param->convertTo0to1(rawValue);
        param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        param->endChangeGesture();
    }
}

void OrionProAudioProcessor::loadPreset(int index)
{
    isLoadingPreset.store(true);
    const auto& presets = OrionParams::getFactoryPresets();
    const int count = static_cast<int>(presets.size());
    int wrapped = index % count;
    if (wrapped < 0) wrapped += count;

    currentPresetIndex.store(wrapped);
    const auto& p = presets[static_cast<size_t>(wrapped)];

    setParamNormalized(OrionParams::osc1, p.osc1);
    setParamNormalized(OrionParams::osc2, p.osc2);
    setParamNormalized(OrionParams::osc3, p.osc3);
    setParamNormalized(OrionParams::noise, p.noise);
    setParamNormalized(OrionParams::fm, p.fm);
    setParamNormalized(OrionParams::fader1, p.fader1);
    setParamNormalized(OrionParams::fader2, p.fader2);
    setParamNormalized(OrionParams::fader3, p.fader3);
    setParamNormalized(OrionParams::fader4, p.fader4);
    setParamNormalized(OrionParams::mixer, p.mixer);
    setParamNormalized(OrionParams::gain, p.gain);
    setParamNormalized(OrionParams::drive, p.drive);
    setParamNormalized(OrionParams::chorus, p.chorus);
    setParamNormalized(OrionParams::attack, p.attack);
    setParamNormalized(OrionParams::decay, p.decay);
    setParamNormalized(OrionParams::sustain, p.sustain);
    setParamNormalized(OrionParams::release, p.release);
    setParamNormalized(OrionParams::lfoAmount, p.lfoAmount);
    setParamNormalized(OrionParams::reverb, p.reverb);
    setParamNormalized(OrionParams::delay, p.delay);
    setParamNormalized(OrionParams::cutoff, p.cutoff);
    setParamNormalized(OrionParams::resonance, p.resonance);
    setParamNormalized(OrionParams::lfoRate, p.lfoRate);
    setParamNormalized(OrionParams::ducking, p.ducking);

    isLoadingPreset.store(false);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

void OrionProAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIndex", currentPresetIndex.load(), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void OrionProAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        if (tree.hasProperty("presetIndex"))
            currentPresetIndex.store(static_cast<int>(tree.getProperty("presetIndex")));
        apvts.replaceState(tree);
    }
}

juce::AudioProcessorEditor* OrionProAudioProcessor::createEditor()
{
    return new OrionProAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OrionProAudioProcessor();
}
