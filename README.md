# Orion Synth Pro

A 16-voice polyphonic VST3 synthesizer and standalone desktop application built with C++17 and JUCE 9.0.7.

## Features
- **3 PolyBLEP Oscillators + Noise + FM**: Morph each oscillator (`Faders 1–3`) smoothly across Sine, Triangle, Saw, and Square/Pulse, add stereo unison spread (`Fader 4`), pink-filtered noise, and Osc 2/3 → Osc 1 frequency modulation.
- **4-Pole Zero-Delay Feedback Filter**: Resonant low-pass State Variable Filter (`CUTOFF`, `RESONANCE`) with envelope contour and LFO modulation.
- **Modulation & Performance**: Amp ADSR (`ATTACK`, `DECAY`, `SUSTAIN`, `RELEASE`), LFO (`LFO`, `RATE`), spring-loaded `PITCH` wheel (`±2` semitones), `MODULATION` wheel (CC1), timbre wheel (CC11), and a 24-key interactive keyboard (`C3`–`B4`, mouse/QWERTY/MIDI).
- **Master Effects Rack**: Analog Drive, Stereo Chorus, host-tempo-synced `DUCKING`, Stereo Ping-Pong `DELAY`, Stereo `REVERB`, and Master `GAIN` with safety soft limiter.
- **16 Factory Presets & DAW Integration**: Full APVTS parameter automation, XML state save/restore, and host BPM/PPQ sync (`Instrument|Synth`).

## Building (Windows / MSVC / CMake)

1. Clone this repository and fetch JUCE 9.0.7 into `JUCE/`:
   ```bash
   git clone --depth 1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git JUCE
   ```
2. Configure and build in Release mode:
   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release --parallel
   ```
   The VST3 bundle (`Orion Synth Pro.vst3`) is automatically copied to `C:\Program Files\Common Files\VST3\` and the standalone executable is output to `build\OrionPro_artefacts\Release\Standalone\Orion Synth Pro.exe`.
