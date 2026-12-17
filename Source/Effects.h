#pragma once

#include <JuceHeader.h>
#include <vector>
#include <cmath>

class OrionEffectsRack
{
public:
    void prepare(double sampleRate, int samplesPerBlock)
    {
        sr = sampleRate > 0.0 ? sampleRate : 44100.0;

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sr;
        spec.maximumBlockSize = static_cast<juce::uint32>(juce::jmax(1, samplesPerBlock));
        spec.numChannels = 2;

        reverb.prepare(spec);
        reverb.reset();

        // Chorus delay buffer (max 60 ms)
        const int chorusSize = static_cast<int>(sr * 0.08) + 8;
        chorusBufL.assign(static_cast<size_t>(chorusSize), 0.0f);
        chorusBufR.assign(static_cast<size_t>(chorusSize), 0.0f);
        chorusWritePos = 0;
        chorusPhase = 0.0;

        // Ping-pong delay buffer (max 2.0 seconds)
        const int delaySize = static_cast<int>(sr * 2.0) + 8;
        delayBufL.assign(static_cast<size_t>(delaySize), 0.0f);
        delayBufR.assign(static_cast<size_t>(delaySize), 0.0f);
        delayWritePos = 0;
        delayLpL = 0.0f;
        delayLpR = 0.0f;

        freeBeatPhase = 0.0;
    }

    struct Params
    {
        float drive = 0.18f;
        float chorus = 0.30f;
        float ducking = 0.0f;
        float delay = 0.18f;
        float reverb = 0.25f;
        float gain = 0.72f;
        double bpm = 120.0;
        double ppqPosition = -1.0;
        bool isPlaying = false;
    };

    void process(juce::AudioBuffer<float>& buffer, const Params& p)
    {
        const int numSamples = buffer.getNumSamples();
        if (numSamples == 0 || buffer.getNumChannels() == 0)
            return;

        auto* chL = buffer.getWritePointer(0);
        auto* chR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : chL;

        // 1. Analog Drive + Stereo Chorus + Ducking + Ping-Pong Delay
        const float driveGain = 1.0f + p.drive * 4.5f;
        const float driveComp = 1.0f / (1.0f + p.drive * 1.45f);

        const int chorusBufLen = static_cast<int>(chorusBufL.size());
        const double chorusRate = 0.65 / sr;

        const int delayBufLen = static_cast<int>(delayBufL.size());
        const double beatSec = 60.0 / juce::jlimit(40.0, 240.0, p.bpm);
        const int delaySamplesL = juce::jlimit(1, delayBufLen - 4, static_cast<int>(beatSec * 0.75 * sr)); // dotted 8th
        const int delaySamplesR = juce::jlimit(1, delayBufLen - 4, static_cast<int>(beatSec * 0.50 * sr)); // 8th
        const float delayFeedback = 0.38f + p.delay * 0.22f;

        const double beatsPerSample = (juce::jlimit(40.0, 240.0, p.bpm) / 60.0) / sr;

        for (int i = 0; i < numSamples; ++i)
        {
            float l = chL[i];
            float r = chR[i];

            // Soft analog saturation
            if (p.drive > 0.001f)
            {
                l = std::tanh(l * driveGain) * driveComp;
                r = std::tanh(r * driveGain) * driveComp;
            }

            // Stereo Chorus
            if (chorusBufLen > 16)
            {
                chorusBufL[static_cast<size_t>(chorusWritePos)] = l;
                chorusBufR[static_cast<size_t>(chorusWritePos)] = r;

                if (p.chorus > 0.005f)
                {
                    const float lfoL = 0.5f + 0.5f * std::sin(static_cast<float>(chorusPhase * juce::MathConstants<double>::twoPi));
                    const float lfoR = 0.5f + 0.5f * std::cos(static_cast<float>(chorusPhase * juce::MathConstants<double>::twoPi));

                    const float dL = (0.004f + lfoL * 0.009f) * static_cast<float>(sr);
                    const float dR = (0.005f + lfoR * 0.009f) * static_cast<float>(sr);

                    const float wetL = readLinear(chorusBufL, chorusWritePos, dL);
                    const float wetR = readLinear(chorusBufR, chorusWritePos, dR);

                    const float mix = p.chorus * 0.55f;
                    l = l * (1.0f - mix * 0.35f) + wetR * mix;
                    r = r * (1.0f - mix * 0.35f) + wetL * mix;
                }

                chorusWritePos = (chorusWritePos + 1) % chorusBufLen;
                chorusPhase += chorusRate;
                if (chorusPhase >= 1.0) chorusPhase -= 1.0;
            }

            // Rhythmic Ducking (Quarter-note sidechain pump)
            if (p.ducking > 0.005f)
            {
                double beatFrac = 0.0;
                if (p.isPlaying && p.ppqPosition >= 0.0)
                {
                    double pos = p.ppqPosition + static_cast<double>(i) * beatsPerSample;
                    beatFrac = pos - std::floor(pos);
                }
                else
                {
                    beatFrac = freeBeatPhase;
                }

                // Exponential recovery pump curve (ducks hard at beat 0, recovers smoothly)
                const float recovery = static_cast<float>(1.0 - std::exp(-beatFrac * 5.2));
                const float duckGain = (1.0f - p.ducking * 0.88f) + (p.ducking * 0.88f) * recovery;
                l *= duckGain;
                r *= duckGain;
            }
            freeBeatPhase += beatsPerSample;
            if (freeBeatPhase >= 1.0) freeBeatPhase -= 1.0;

            // Stereo Ping-Pong Delay
            if (delayBufLen > 16)
            {
                int readIdxL = delayWritePos - delaySamplesL;
                if (readIdxL < 0) readIdxL += delayBufLen;
                int readIdxR = delayWritePos - delaySamplesR;
                if (readIdxR < 0) readIdxR += delayBufLen;

                const float tapL = delayBufL[static_cast<size_t>(readIdxL)];
                const float tapR = delayBufR[static_cast<size_t>(readIdxR)];

                // Warm high-cut in feedback
                delayLpL = delayLpL * 0.55f + tapL * 0.45f;
                delayLpR = delayLpR * 0.55f + tapR * 0.45f;

                delayBufL[static_cast<size_t>(delayWritePos)] = l + delayLpR * delayFeedback;
                delayBufR[static_cast<size_t>(delayWritePos)] = r + delayLpL * delayFeedback;

                if (p.delay > 0.005f)
                {
                    const float dMix = p.delay * 0.52f;
                    l += tapL * dMix;
                    r += tapR * dMix;
                }

                delayWritePos = (delayWritePos + 1) % delayBufLen;
            }

            chL[i] = l;
            if (chR != chL)
                chR[i] = r;
        }

        // 2. Stereo Reverb
        if (p.reverb > 0.005f)
        {
            juce::dsp::Reverb::Parameters rp;
            rp.roomSize   = 0.48f + p.reverb * 0.44f;
            rp.damping    = 0.42f;
            rp.wetLevel   = p.reverb * 0.48f;
            rp.dryLevel   = 1.0f - p.reverb * 0.18f;
            rp.width      = 0.92f;
            rp.freezeMode = 0.0f;
            reverb.setParameters(rp);

            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            reverb.process(ctx);
        }

        // 3. Master Output Gain + Gentle Limiter
        const float outGain = p.gain * 1.35f;
        for (int i = 0; i < numSamples; ++i)
        {
            float l = chL[i] * outGain;
            float r = chR[i] * outGain;

            // Soft ceiling safety clip above +/- 0.92
            chL[i] = softLimit(l);
            if (chR != chL)
                chR[i] = softLimit(r);
        }
    }

private:
    double sr = 44100.0;
    juce::dsp::Reverb reverb;

    std::vector<float> chorusBufL, chorusBufR;
    int chorusWritePos = 0;
    double chorusPhase = 0.0;

    std::vector<float> delayBufL, delayBufR;
    int delayWritePos = 0;
    float delayLpL = 0.0f, delayLpR = 0.0f;
    double freeBeatPhase = 0.0;

    static float readLinear(const std::vector<float>& buf, int writePos, float delaySamples)
    {
        const int len = static_cast<int>(buf.size());
        float pos = static_cast<float>(writePos) - delaySamples;
        while (pos < 0.0f) pos += static_cast<float>(len);
        const int idx0 = static_cast<int>(pos) % len;
        const int idx1 = (idx0 + 1) % len;
        const float frac = pos - std::floor(pos);
        return buf[static_cast<size_t>(idx0)] + (buf[static_cast<size_t>(idx1)] - buf[static_cast<size_t>(idx0)]) * frac;
    }

    static float softLimit(float x)
    {
        if (std::abs(x) <= 0.85f) return x;
        return std::tanh(x * 0.9f) * 1.05f;
    }
};
