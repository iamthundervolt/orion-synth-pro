#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>

struct OrionVoiceParams
{
    float osc1 = 0.85f;
    float osc2 = 0.65f;
    float osc3 = 0.45f;
    float noise = 0.05f;
    float fm = 0.10f;

    float fader1 = 0.66f;
    float fader2 = 0.72f;
    float fader3 = 0.33f;
    float fader4 = 0.42f; // Unison stereo spread

    float mixer = 0.72f;
    float attack = 0.015f;
    float decay = 0.45f;
    float sustain = 0.72f;
    float release = 0.55f;

    float lfoAmount = 0.15f;
    float lfoRate = 2.2f;
    float cutoff = 4200.0f;
    float resonance = 0.28f;

    float pitchWheel = 0.0f; // -1..1 (+/- 2 semitones)
    float modWheel = 0.0f;   // 0..1
    float auxWheel = 0.0f;   // 0..1 (Timbre / Filter & FM macro)
};

class OrionSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class OrionVoice : public juce::SynthesiserVoice
{
public:
    OrionVoice() = default;

    void prepare(double sampleRate, int /*samplesPerBlock*/)
    {
        sr = sampleRate > 0.0 ? sampleRate : 44100.0;
        ampAdsr.setSampleRate(sr);
        filtAdsr.setSampleRate(sr);

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sr;
        spec.maximumBlockSize = 64;
        spec.numChannels = 2;

        filterStage1.prepare(spec);
        filterStage2.prepare(spec);
        filterStage1.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        filterStage2.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    }

    void setVoiceParams(const OrionVoiceParams* p) { params = p; }

    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<OrionSound*>(sound) != nullptr;
    }

    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int currentPitchWheelPosition) override
    {
        baseMidiNote = midiNoteNumber;
        noteVelocity = juce::jlimit(0.05f, 1.0f, velocity);
        midiPitchBendNorm = (static_cast<float>(currentPitchWheelPosition) - 8192.0f) / 8192.0f;

        // Slight analog phase randomization for lush polyphonic chords
        phase1L = randFloat() * 0.15;
        phase1R = phase1L + 0.07;
        phase2L = randFloat() * 0.35;
        phase2R = phase2L + 0.13;
        phase3  = randFloat() * 0.25;
        lfoPhase = 0.0;

        filterStage1.reset();
        filterStage2.reset();

        updateAdsr();
        ampAdsr.noteOn();
        filtAdsr.noteOn();
    }

    void stopNote(float /*velocity*/, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            ampAdsr.noteOff();
            filtAdsr.noteOff();
        }
        else
        {
            clearCurrentNote();
            ampAdsr.reset();
            filtAdsr.reset();
        }
    }

    void pitchWheelMoved(int newPitchWheelValue) override
    {
        midiPitchBendNorm = (static_cast<float>(newPitchWheelValue) - 8192.0f) / 8192.0f;
    }

    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (!isVoiceActive() || params == nullptr)
            return;

        updateAdsr();

        auto* outL = outputBuffer.getWritePointer(0);
        auto* outR = outputBuffer.getNumChannels() > 1 ? outputBuffer.getWritePointer(1) : outL;

        const double invSr = 1.0 / sr;
        const float unison = params->fader4;
        const float detuneRatioL = 1.0f - unison * 0.011f;
        const float detuneRatioR = 1.0f + unison * 0.011f;

        const float effectiveMod = juce::jlimit(0.0f, 1.0f, params->lfoAmount + params->modWheel * 0.65f);
        const float effectiveFM  = juce::jlimit(0.0f, 1.0f, params->fm + params->auxWheel * 0.45f);

        // Combine UI pitch wheel and MIDI pitch bend
        const float totalBend = juce::jlimit(-1.0f, 1.0f, params->pitchWheel + midiPitchBendNorm);

        for (int i = 0; i < numSamples; ++i)
        {
            const float ampEnv = ampAdsr.getNextSample();
            const float filtEnv = filtAdsr.getNextSample();

            if (!ampAdsr.isActive())
            {
                clearCurrentNote();
                break;
            }

            // LFO
            lfoPhase += params->lfoRate * invSr;
            if (lfoPhase >= 1.0) lfoPhase -= 1.0;
            const float lfoVal = std::sin(static_cast<float>(lfoPhase * juce::MathConstants<double>::twoPi));

            // Vibrato from mod wheel + slight pitch bend
            const float vibratoSemis = lfoVal * (params->modWheel * 0.35f + params->lfoAmount * 0.06f);
            const float bendSemis = totalBend * 2.0f + vibratoSemis;
            const double baseFreq = 440.0 * std::pow(2.0, (static_cast<double>(baseMidiNote) + bendSemis - 69.0) / 12.0);

            const double inc1L = baseFreq * detuneRatioL * invSr;
            const double inc1R = baseFreq * detuneRatioR * invSr;
            const double inc2L = baseFreq * 1.0035 * detuneRatioL * invSr;
            const double inc2R = baseFreq * 0.9965 * detuneRatioR * invSr;
            const double inc3  = baseFreq * 0.5 * invSr; // Sub / harmonic 3rd oscillator

            // Osc 3 (sub/harmonic)
            const float s3 = evalMorphOsc(phase3, inc3, params->fader3);
            phase3 += inc3;
            if (phase3 >= 1.0) phase3 -= 1.0;

            // Osc 2 (also acts as FM modulator)
            const float s2L = evalMorphOsc(phase2L, inc2L, params->fader2);
            const float s2R = evalMorphOsc(phase2R, inc2R, params->fader2);
            phase2L += inc2L;
            phase2R += inc2R;
            if (phase2L >= 1.0) phase2L -= 1.0;
            if (phase2R >= 1.0) phase2R -= 1.0;

            // FM phase offset into Osc 1
            const double fmModL = static_cast<double>(s2L * 0.65f + s3 * 0.35f) * static_cast<double>(effectiveFM * effectiveFM * 0.55f);
            const double fmModR = static_cast<double>(s2R * 0.65f + s3 * 0.35f) * static_cast<double>(effectiveFM * effectiveFM * 0.55f);

            const double p1L = wrapPhase(phase1L + fmModL);
            const double p1R = wrapPhase(phase1R + fmModR);

            const float s1L = evalMorphOsc(p1L, inc1L, params->fader1);
            const float s1R = evalMorphOsc(p1R, inc1R, params->fader1);

            phase1L += inc1L;
            phase1R += inc1R;
            if (phase1L >= 1.0) phase1L -= 1.0;
            if (phase1R >= 1.0) phase1R -= 1.0;

            // Pink-ish noise
            const float white = randFloat() * 2.0f - 1.0f;
            pinkState = 0.96f * pinkState + 0.04f * white;
            const float noiseSig = (white * 0.45f + pinkState * 1.4f) * params->noise * 0.55f;

            // Mixer balance between Osc 1 and Osc 2/3 harmonic bus
            const float busBlend = 0.35f + params->mixer * 0.85f;
            const float stereoSpread = unison * 0.65f;

            const float oscMixL = s1L * params->osc1 + (s2L * params->osc2 + s3 * params->osc3) * busBlend;
            const float oscMixR = s1R * params->osc1 + (s2R * params->osc2 + s3 * params->osc3) * busBlend;

            // Crossfade mono/stereo unison width
            const float mid = 0.5f * (oscMixL + oscMixR);
            float sigL = mid + (oscMixL - mid) * (0.25f + stereoSpread) + noiseSig;
            float sigR = mid + (oscMixR - mid) * (0.25f + stereoSpread) + noiseSig;

            // Filter modulation (Cutoff + Envelope + LFO + Aux wheel + Velocity)
            const float envOctaves = filtEnv * (1.2f + params->resonance * 1.6f) * noteVelocity;
            const float lfoOctaves = lfoVal * effectiveMod * 2.2f;
            const float auxOctaves = params->auxWheel * 1.5f;

            float dynCutoff = params->cutoff * std::pow(2.0f, envOctaves * 0.6f + lfoOctaves + auxOctaves);
            dynCutoff = juce::jlimit(25.0f, static_cast<float>(sr * 0.44), dynCutoff);

            const float res = juce::jlimit(0.65f, 6.5f, 0.707f + params->resonance * 5.2f);
            filterStage1.setCutoffFrequency(dynCutoff);
            filterStage1.setResonance(res);
            filterStage2.setCutoffFrequency(dynCutoff);
            filterStage2.setResonance(0.707f + params->resonance * 1.1f);

            sigL = filterStage2.processSample(0, filterStage1.processSample(0, sigL));
            sigR = filterStage2.processSample(1, filterStage1.processSample(1, sigR));

            const float voiceGain = ampEnv * noteVelocity * 0.24f;
            outL[startSample + i] += sigL * voiceGain;
            if (outR != outL)
                outR[startSample + i] += sigR * voiceGain;
        }
    }

private:
    const OrionVoiceParams* params = nullptr;
    double sr = 44100.0;
    int baseMidiNote = 60;
    float noteVelocity = 1.0f;
    float midiPitchBendNorm = 0.0f;

    double phase1L = 0.0, phase1R = 0.0;
    double phase2L = 0.0, phase2R = 0.0;
    double phase3  = 0.0;
    double lfoPhase = 0.0;
    float pinkState = 0.0f;
    uint32_t rngState = 0x12345678u;

    juce::ADSR ampAdsr, filtAdsr;
    juce::dsp::StateVariableTPTFilter<float> filterStage1, filterStage2;

    void updateAdsr()
    {
        if (params == nullptr) return;
        juce::ADSR::Parameters ap;
        ap.attack  = params->attack;
        ap.decay   = params->decay;
        ap.sustain = params->sustain;
        ap.release = params->release;
        ampAdsr.setParameters(ap);

        juce::ADSR::Parameters fp;
        fp.attack  = juce::jmax(0.002f, params->attack * 0.65f);
        fp.decay   = juce::jmax(0.04f, params->decay * 0.85f);
        fp.sustain = params->sustain * 0.45f;
        fp.release = params->release * 0.85f;
        filtAdsr.setParameters(fp);
    }

    float randFloat()
    {
        rngState = rngState * 1664525u + 1013904223u;
        return static_cast<float>(rngState & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    }

    static double wrapPhase(double p)
    {
        p -= std::floor(p);
        return p < 0.0 ? p + 1.0 : p;
    }

    static float polyBlep(double t, double dt)
    {
        if (dt <= 0.0) return 0.0f;
        if (t < dt)
        {
            double x = t / dt;
            return static_cast<float>(x + x - x * x - 1.0);
        }
        if (t > 1.0 - dt)
        {
            double x = (t - 1.0) / dt;
            return static_cast<float>(x * x + x + x + 1.0);
        }
        return 0.0f;
    }

    // Smooth morph: 0.0 Sine -> 0.33 Triangle -> 0.66 Saw -> 1.0 Square/Pulse
    static float evalMorphOsc(double p, double dt, float morph)
    {
        const float sine = std::sin(static_cast<float>(p * juce::MathConstants<double>::twoPi));
        const float tri  = 1.0f - 4.0f * std::abs(static_cast<float>(p) - 0.5f);

        float saw = static_cast<float>(2.0 * p - 1.0);
        saw -= polyBlep(p, dt);

        float sq = (p < 0.5) ? 1.0f : -1.0f;
        sq += polyBlep(p, dt);
        sq -= polyBlep(wrapPhase(p + 0.5), dt);

        if (morph < 0.3333f)
        {
            float t = morph / 0.3333f;
            return sine + (tri - sine) * t;
        }
        if (morph < 0.6666f)
        {
            float t = (morph - 0.3333f) / 0.3333f;
            return tri + (saw - tri) * t;
        }
        float t = (morph - 0.6666f) / 0.3334f;
        return saw + (sq - saw) * t;
    }
};
