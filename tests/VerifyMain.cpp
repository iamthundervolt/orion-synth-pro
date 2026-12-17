#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cmath>
#include <iostream>

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI guiInit;

    std::cout << "=== Orion Pro VST3 / DSP Verification ===" << std::endl;

    OrionProAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);

    // Test 1: Check all 16 presets produce valid audio on MIDI NoteOn
    bool allOk = true;
    for (int preset = 0; preset < proc.getNumPrograms(); ++preset)
    {
        proc.setCurrentProgram(preset);

        juce::AudioBuffer<float> buf(2, 2048);
        buf.clear();
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)110), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 64, (juce::uint8)100), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 67, (juce::uint8)100), 0);

        proc.processBlock(buf, midi);

        float peak = 0.0f;
        double sumSq = 0.0;
        bool hasNan = false;
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* ptr = buf.getReadPointer(ch);
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                if (!std::isfinite(ptr[i])) hasNan = true;
                peak = juce::jmax(peak, std::abs(ptr[i]));
                sumSq += static_cast<double>(ptr[i]) * static_cast<double>(ptr[i]);
            }
        }
        const double rms = std::sqrt(sumSq / (2.0 * buf.getNumSamples()));
        std::cout << "Preset " << (preset + 1) << " (" << proc.getProgramName(preset)
                  << "): RMS=" << rms << ", Peak=" << peak
                  << ", Finite=" << (hasNan ? "NO" : "YES") << std::endl;

        if (hasNan || rms < 0.0005 || peak > 1.25f)
            allOk = false;

        juce::MidiBuffer offMidi;
        offMidi.addEvent(juce::MidiMessage::allNotesOff(1), 0);
        proc.processBlock(buf, offMidi);
    }

    // Test 2: State save/restore round-trip
    proc.setCurrentProgram(5);
    juce::MemoryBlock stateBlock;
    proc.getStateInformation(stateBlock);
    proc.setCurrentProgram(0);
    proc.setStateInformation(stateBlock.getData(), static_cast<int>(stateBlock.getSize()));
    const bool stateRestored = (proc.getCurrentProgram() == 5);
    std::cout << "State round-trip test: " << (stateRestored ? "PASS" : "FAIL")
              << " (bytes=" << stateBlock.getSize() << ")" << std::endl;
    if (!stateRestored) allOk = false;

    // Test 3: Reset to Preset 1 and render GUI snapshot
    proc.setCurrentProgram(0);
    {
        std::cout << "[Step 3a] Calling createEditor()..." << std::endl << std::flush;
        std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
        std::cout << "[Step 3b] Calling setSize()..." << std::endl << std::flush;
        editor->setSize(1050, 700);
        std::cout << "[Step 3c] Calling createComponentSnapshot()..." << std::endl << std::flush;
        auto img = editor->createComponentSnapshot(editor->getLocalBounds());
        std::cout << "[Step 3d] Snapshot created: " << img.getWidth() << "x" << img.getHeight() << std::endl << std::flush;

        juce::File outFile;
        if (argc > 1)
            outFile = juce::File(argv[1]);
        else
            outFile = juce::File::getCurrentWorkingDirectory().getChildFile("orion_verify_ui.png");

        outFile.getParentDirectory().createDirectory();
        juce::PNGImageFormat png;
        if (auto stream = outFile.createOutputStream())
        {
            png.writeImageToStream(img, *stream);
            std::cout << "UI Snapshot saved: " << outFile.getFullPathName()
                      << " (" << img.getWidth() << "x" << img.getHeight() << ")" << std::endl;
        }
        else
        {
            std::cerr << "Failed to write UI snapshot!" << std::endl;
            allOk = false;
        }
    }

    std::cout << "Overall Verification: " << (allOk ? "PASS" : "FAIL") << std::endl;
    return allOk ? 0 : 1;
}
