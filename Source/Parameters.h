#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

namespace OrionParams
{
    inline constexpr const char* osc1      = "osc1";
    inline constexpr const char* osc2      = "osc2";
    inline constexpr const char* osc3      = "osc3";
    inline constexpr const char* noise     = "noise";
    inline constexpr const char* fm        = "fm";

    inline constexpr const char* fader1    = "fader1";
    inline constexpr const char* fader2    = "fader2";
    inline constexpr const char* fader3    = "fader3";
    inline constexpr const char* fader4    = "fader4";

    inline constexpr const char* mixer     = "mixer";
    inline constexpr const char* gain      = "gain";
    inline constexpr const char* drive     = "drive";
    inline constexpr const char* chorus    = "chorus";

    inline constexpr const char* attack    = "attack";
    inline constexpr const char* decay     = "decay";
    inline constexpr const char* sustain   = "sustain";
    inline constexpr const char* release   = "release";

    inline constexpr const char* lfoAmount = "lfoAmount";
    inline constexpr const char* reverb    = "reverb";
    inline constexpr const char* delay     = "delay";

    inline constexpr const char* cutoff    = "cutoff";
    inline constexpr const char* resonance = "resonance";
    inline constexpr const char* lfoRate   = "lfoRate";
    inline constexpr const char* ducking   = "ducking";

    inline constexpr const char* pitchWheel = "pitchWheel";
    inline constexpr const char* modWheel   = "modWheel";
    inline constexpr const char* auxWheel   = "auxWheel";

    inline juce::String getDisplayLabel(const juce::String& paramID)
    {
        if (paramID == osc1)       return "OSC 1 LEVEL";
        if (paramID == osc2)       return "OSC 2 LEVEL";
        if (paramID == osc3)       return "OSC 3 LEVEL";
        if (paramID == noise)      return "NOISE LEVEL";
        if (paramID == fm)         return "FM DEPTH";
        if (paramID == fader1)     return "1: OSC 1 WAVE";
        if (paramID == fader2)     return "2: OSC 2 WAVE";
        if (paramID == fader3)     return "3: OSC 3 WAVE";
        if (paramID == fader4)     return "4: UNISON SPREAD";
        if (paramID == mixer)      return "MIXER SUB/OSC";
        if (paramID == gain)       return "MASTER GAIN";
        if (paramID == drive)      return "ANALOG DRIVE";
        if (paramID == chorus)     return "STEREO CHORUS";
        if (paramID == attack)     return "AMP ATTACK";
        if (paramID == decay)      return "AMP DECAY";
        if (paramID == sustain)    return "AMP SUSTAIN";
        if (paramID == release)    return "AMP RELEASE";
        if (paramID == lfoAmount)  return "LFO DEPTH";
        if (paramID == reverb)     return "REVERB MIX";
        if (paramID == delay)      return "DELAY MIX";
        if (paramID == cutoff)     return "FILTER CUTOFF";
        if (paramID == resonance)  return "FILTER RESONANCE";
        if (paramID == lfoRate)    return "LFO RATE";
        if (paramID == ducking)    return "DUCKING AMOUNT";
        if (paramID == pitchWheel) return "PITCH BEND";
        if (paramID == modWheel)   return "MODULATION";
        if (paramID == auxWheel)   return "TIMBRE MOD";
        return paramID.toUpperCase();
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        auto pctRange = juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f);

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ osc1, 1 }, "OSC 1", pctRange, 0.85f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ osc2, 1 }, "OSC 2", pctRange, 0.65f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ osc3, 1 }, "OSC 3", pctRange, 0.45f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ noise, 1 }, "Noise", pctRange, 0.05f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ fm, 1 }, "FM", pctRange, 0.12f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ fader1, 1 }, "Fader 1 (Osc 1 Wave)", pctRange, 0.65f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ fader2, 1 }, "Fader 2 (Osc 2 Wave)", pctRange, 0.72f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ fader3, 1 }, "Fader 3 (Osc 3 Wave)", pctRange, 0.35f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ fader4, 1 }, "Fader 4 (Unison)", pctRange, 0.40f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ mixer, 1 }, "Mixer", pctRange, 0.70f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ gain, 1 }, "Gain", pctRange, 0.72f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ drive, 1 }, "Drive", pctRange, 0.18f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ chorus, 1 }, "Chorus", pctRange, 0.30f));

        auto timeRange = juce::NormalisableRange<float>(0.002f, 5.0f, 0.001f, 0.32f);
        auto relRange  = juce::NormalisableRange<float>(0.005f, 8.0f, 0.001f, 0.32f);

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ attack, 1 }, "Attack", timeRange, 0.015f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ decay, 1 }, "Decay", timeRange, 0.45f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ sustain, 1 }, "Sustain", pctRange, 0.72f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ release, 1 }, "Release", relRange, 0.55f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ lfoAmount, 1 }, "LFO Depth", pctRange, 0.15f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ reverb, 1 }, "Reverb", pctRange, 0.25f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ delay, 1 }, "Delay", pctRange, 0.18f));

        auto cutoffRange = juce::NormalisableRange<float>(25.0f, 18000.0f, 0.5f, 0.28f);
        auto lfoRateRange = juce::NormalisableRange<float>(0.05f, 20.0f, 0.01f, 0.35f);

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ cutoff, 1 }, "Cutoff", cutoffRange, 4200.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ resonance, 1 }, "Resonance", pctRange, 0.28f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ lfoRate, 1 }, "LFO Rate", lfoRateRange, 2.2f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ducking, 1 }, "Ducking", pctRange, 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ pitchWheel, 1 }, "Pitch Wheel",
            juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ modWheel, 1 }, "Modulation Wheel", pctRange, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ auxWheel, 1 }, "Timbre Wheel", pctRange, 0.0f));

        return { params.begin(), params.end() };
    }

    struct PresetData
    {
        const char* name;
        float osc1, osc2, osc3, noise, fm;
        float fader1, fader2, fader3, fader4;
        float mixer, gain, drive, chorus;
        float attack, decay, sustain, release;
        float lfoAmount, reverb, delay;
        float cutoff, resonance, lfoRate, ducking;
    };

    inline const std::array<PresetData, 16>& getFactoryPresets()
    {
        static const std::array<PresetData, 16> presets = {{
            // 1: Preset 1 - Classic Warm Orion Poly Saw (matches default visual aesthetic)
            { "Preset 1",
              0.85f, 0.65f, 0.45f, 0.05f, 0.10f,
              0.66f, 0.72f, 0.33f, 0.42f,
              0.72f, 0.72f, 0.18f, 0.30f,
              0.015f, 0.45f, 0.72f, 0.55f,
              0.15f, 0.25f, 0.18f,
              4200.0f, 0.28f, 2.2f, 0.0f },

            // 2: Analog Brass
            { "Preset 2: Brass",
              0.90f, 0.82f, 0.35f, 0.08f, 0.05f,
              0.68f, 0.70f, 0.65f, 0.58f,
              0.80f, 0.72f, 0.28f, 0.35f,
              0.065f, 0.55f, 0.78f, 0.38f,
              0.12f, 0.28f, 0.12f,
              2600.0f, 0.34f, 4.8f, 0.0f },

            // 3: Nebula Pad
            { "Preset 3: Nebula",
              0.75f, 0.78f, 0.70f, 0.14f, 0.18f,
              0.42f, 0.68f, 0.85f, 0.82f,
              0.78f, 0.68f, 0.15f, 0.68f,
              0.65f, 1.80f, 0.85f, 1.90f,
              0.32f, 0.65f, 0.38f,
              1900.0f, 0.38f, 0.45f, 0.15f },

            // 4: Sub Bass 808/Moog
            { "Preset 4: Sub",
              0.95f, 0.45f, 0.88f, 0.02f, 0.08f,
              0.15f, 0.55f, 0.05f, 0.12f,
              0.88f, 0.78f, 0.45f, 0.05f,
              0.004f, 0.32f, 0.65f, 0.18f,
              0.04f, 0.04f, 0.0f,
              520.0f, 0.32f, 1.2f, 0.0f },

            // 5: FM Glass Keys
            { "Preset 5: Glass",
              0.88f, 0.40f, 0.25f, 0.04f, 0.72f,
              0.05f, 0.12f, 0.30f, 0.28f,
              0.68f, 0.70f, 0.08f, 0.42f,
              0.003f, 0.78f, 0.22f, 0.85f,
              0.10f, 0.45f, 0.35f,
              7800.0f, 0.18f, 3.1f, 0.0f },

            // 6: Pump Synthwave
            { "Preset 6: Pump",
              0.85f, 0.85f, 0.60f, 0.06f, 0.12f,
              0.67f, 0.69f, 0.92f, 0.75f,
              0.82f, 0.74f, 0.30f, 0.50f,
              0.008f, 0.42f, 0.80f, 0.35f,
              0.18f, 0.35f, 0.32f,
              3100.0f, 0.42f, 1.8f, 0.68f },

            // 7: Acid Lead
            { "Preset 7: Acid",
              0.92f, 0.55f, 0.20f, 0.03f, 0.22f,
              0.95f, 0.66f, 0.90f, 0.15f,
              0.76f, 0.70f, 0.58f, 0.10f,
              0.003f, 0.28f, 0.24f, 0.16f,
              0.24f, 0.14f, 0.26f,
              1150.0f, 0.78f, 3.5f, 0.0f },

            // 8: Pluck Arp
            { "Preset 8: Pluck",
              0.82f, 0.74f, 0.30f, 0.05f, 0.28f,
              0.62f, 0.88f, 0.35f, 0.45f,
              0.75f, 0.74f, 0.20f, 0.36f,
              0.002f, 0.24f, 0.08f, 0.28f,
              0.08f, 0.32f, 0.44f,
              3400.0f, 0.36f, 2.8f, 0.0f },

            // 9: Cosmic Organ
            { "Preset 9: Organ",
              0.80f, 0.80f, 0.75f, 0.04f, 0.34f,
              0.08f, 0.32f, 0.95f, 0.35f,
              0.78f, 0.70f, 0.26f, 0.55f,
              0.008f, 0.15f, 0.92f, 0.18f,
              0.20f, 0.38f, 0.16f,
              4900.0f, 0.22f, 5.6f, 0.0f },

            // 10: Dark Reese
            { "Preset 10: Reese",
              0.90f, 0.90f, 0.70f, 0.10f, 0.16f,
              0.66f, 0.72f, 0.64f, 0.94f,
              0.85f, 0.72f, 0.62f, 0.40f,
              0.030f, 0.60f, 0.88f, 0.45f,
              0.28f, 0.18f, 0.08f,
              920.0f, 0.46f, 0.85f, 0.0f },

            // 11: Tape Keys
            { "Preset 11: Tape",
              0.78f, 0.62f, 0.40f, 0.18f, 0.14f,
              0.34f, 0.48f, 0.22f, 0.32f,
              0.70f, 0.72f, 0.32f, 0.48f,
              0.012f, 0.65f, 0.52f, 0.62f,
              0.22f, 0.40f, 0.28f,
              2150.0f, 0.24f, 1.1f, 0.0f },

            // 12: Supersaw Anthem
            { "Preset 12: Anthem",
              0.92f, 0.88f, 0.72f, 0.12f, 0.06f,
              0.68f, 0.68f, 0.68f, 0.98f,
              0.88f, 0.68f, 0.25f, 0.78f,
              0.018f, 0.50f, 0.85f, 0.70f,
              0.12f, 0.52f, 0.36f,
              9500.0f, 0.26f, 1.5f, 0.42f },

            // 13: FM Bell Choir
            { "Preset 13: Choir",
              0.76f, 0.65f, 0.58f, 0.20f, 0.58f,
              0.04f, 0.26f, 0.42f, 0.72f,
              0.72f, 0.68f, 0.12f, 0.65f,
              0.38f, 1.20f, 0.75f, 1.60f,
              0.26f, 0.72f, 0.30f,
              5200.0f, 0.30f, 0.75f, 0.0f },

            // 14: Industrial Growl
            { "Preset 14: Growl",
              0.88f, 0.80f, 0.65f, 0.22f, 0.85f,
              0.74f, 0.94f, 0.85f, 0.64f,
              0.84f, 0.70f, 0.78f, 0.28f,
              0.010f, 0.48f, 0.82f, 0.30f,
              0.45f, 0.20f, 0.15f,
              1850.0f, 0.62f, 4.2f, 0.25f },

            // 15: Midnight Strings
            { "Preset 15: Strings",
              0.82f, 0.84f, 0.68f, 0.08f, 0.05f,
              0.65f, 0.68f, 0.72f, 0.86f,
              0.76f, 0.68f, 0.16f, 0.72f,
              0.42f, 0.95f, 0.88f, 1.35f,
              0.24f, 0.60f, 0.22f,
              3600.0f, 0.22f, 3.8f, 0.0f },

            // 16: Solar Lead
            { "Preset 16: Solar",
              0.92f, 0.76f, 0.48f, 0.06f, 0.30f,
              0.70f, 0.96f, 0.50f, 0.52f,
              0.80f, 0.72f, 0.36f, 0.38f,
              0.005f, 0.40f, 0.78f, 0.42f,
              0.18f, 0.34f, 0.42f,
              6400.0f, 0.40f, 5.2f, 0.0f }
        }};
        return presets;
    }
}
