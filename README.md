# dvd.filterbank — 0.3.0
Original dual nonlinear filter and passive-style EQ with rhythmic modulation. An independent development prototype; no third-party product branding or assets.

## Excitation
Use the small slider under each cell to select Classic (v0.2 core), Pressure (compression and a second low-pass), Scream (band feedback), Aerial (differentiator and detuned resonator), or Erosion (slew-limited, biased drive).
B TO A sends the damped output of B back to A, with negative or positive polarity. DAMP FREQ sets the feedback low-pass. RES DRIVE adds regenerative band feedback. Start with low monitoring levels. High regeneration can sustain a tone after the input stops.
LEVEL MATCH blends in stereo-linked RMS compensation before the output trim. It can boost up to 12 dB and is not a limiter. The display approximates the core response without the extra stages or feedback. Model switches are discrete and may click.
Try Pressure Bus, Scream Sweep, Aerial Pair and Eroded Return. All five older presets use Classic by default.

## macOS
Extract plugins.zip and copy the whole universal VST3 bundle to ~/Library/Audio/Plug-Ins/VST3. This build is ad-hoc signed, not notarized.

## Signal
Input saturation → cell A/B (continuously variable series/parallel) → EQ → output.
EQ can alternatively be placed before input saturation. LP–BP–HP–notch morph, independent cutoff/resonance, filter balance (parallel contribution), variable harmonic ratio, interstage drive, input FM/AM and A-to-B audio-rate cross FM. Envelope attack/release and bipolar A/B frequency depth. The original envelope parameter also has its original influence on B, for patch compatibility.

## Rhythm / modulation
* Sine, triangle, ramp, falling ramp, pulse, sample & hold, eight-step rhythm.
* Free 0.03–20 Hz or host BPM + PPQ sync. With stopped/no host transport the oscillator free-runs at the available tempo (120 default).
* A/B depth in octaves, amplitude depth, stereo phase offset, swing and glide for rhythm.
* The graph shows instantaneous linearized responses, not measured nonlinear response.
* Nine patch starters. Set Shape = RHYTHM to hear the eight step faders.

## Windows
Open the latest successful [Actions run](https://github.com/therubyc/dvd.filterbank/actions) and download the Windows x64 artifact. Extract; copy the entire .vst3 bundle to C:\Program Files\Common Files\VST3, rescan in Live.

Local: Visual Studio 2022 Desktop C++, Git, CMake 3.22+:
    cmake -S . -B build -A x64
    cmake --build build --config Release --target dvd_filter_VST3 dvd_filter_test
    ctest --test-dir build -C Release --output-on-failure

Native JUCE build has 4x oversampling and host-automatable parameters. C++ engine tests can run without JUCE: g++ -std=c++17 -O2 tests/Smoke.cpp -o smoke && ./smoke.
Tests cover the original DSP and new tempo phase, rhythm, mode morph and nonlinear stress cases. Full DAW audition and GUI validation remain necessary. Passive EQ is a digital curve approximation, not a component model.

## License
Project source is licensed under GNU AGPL v3 (see [LICENSE](LICENSE)).
The build uses JUCE 8.0.6 under its AGPLv3 licensing option and third-party components bundled by that dependency; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
No third-party product branding, proprietary source, assets, presets, or circuit captures are included. The project is distributed without warranty. The VST3 build is experimental and not a verified hardware emulation.
