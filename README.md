# Syrup

An open-source wavetable synthesizer in VST3 format, built with [JUCE 8](https://juce.com)
and inspired by Serum's workflow.

![screenshot](docs/screenshot.png)

## Features

- **Two wavetable oscillators** with eight built-in band-limited tables
  (Sine, Shape Morph, PWM Sweep, Saw Stack, Formant, Analog, Vowel, Phase),
  WT-position morphing, coarse/fine tuning and per-oscillator levels
- **Mip-mapped band-limiting** (Serum style): every table stores extra
  harmonic-ceiling levels, and the oscillator picks the highest level that
  stays alias-free for the current pitch
- **Per-oscillator unison** up to 16 voices with detune, stereo spread,
  blend and random phase
- **Sub and noise oscillators** (sub: triangle/square/saw at ±octaves,
  noise with colour control)
- **Filter section**: ladder or state-variable models, LP/HP/BP/Notch,
  resonance, drive and per-voice stereo filtering
- **4 envelopes + 4 LFOs** with classic shapes (including sample & hold)
- **16-slot modulation matrix** with envelopes, LFOs, macros, wheel, bend,
  aftertouch, velocity and keyfollow as sources; oscillator position,
  levels, filter, amp, pan and unison detune as destinations, with
  bipolar amounts and curves
- **Poly / mono / legato** modes with configurable polyphony and glide
- **Preset browser** with four factory presets, user preset save/load and
  standard host state support
- **WebView UI** (Svelte + Vite) embedded into the plugin binary — no
  external files at runtime

## Building

Prerequisites: CMake ≥ 3.24, Ninja, a C++20 compiler (Xcode / MSVC /
GCC/Clang), Node.js ≥ 18 for the UI.

```sh
git clone --recursive https://github.com/its-mochafox/syrup.git
cd syrup
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The VST3 plugin ends up in `build/Syrup_artefacts/Release/VST3/`.

macOS universal builds:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

On Linux the build needs the usual JUCE dependencies plus WebKitGTK:

```sh
sudo apt-get install -y ninja-build libasound2-dev libjack-jackd2-dev \
    libfreetype-dev libfontconfig1-dev libx11-dev libxrandr-dev \
    libxinerama-dev libcurl4-openssl-dev libdbus-1-3 \
    libwebkit2gtk-4.1-dev libgtk-3-dev
```

### UI development

The frontend lives in `ui/` (Svelte + Vite). To work on it with hot reload,
run the dev server and point the plugin at it:

```sh
cd ui && npm install && npm run dev
```

Then launch the plugin with:

```sh
SYRUP_UI_DEV_URL=http://localhost:5173 <your DAW or pluginval>
```

The production build (`npm run build`, run automatically by CMake) is
embedded into the plugin binary as byte arrays by
`cmake/GenerateEmbeddedAssets.cmake`.

## Tests

The DSP core is framework-free and covered by a [Catch2](https://catch2.net)
suite (FFT, wavetables/mips, oscillators, filters, envelopes, LFOs,
modulation, voices, voice management, table factory):

```sh
cmake -B build -G Ninja
cmake --build build --target syrup_tests
ctest --test-dir build --output-on-failure
```

## Project layout

```
dsp/        framework-free DSP core (C++20, no JUCE)
plugin/     JUCE plugin layer: processor, APVTS parameters, WebView editor,
            preset manager, embedded assets
ui/         Svelte + Vite frontend (built into ui/dist, embedded at build time)
resources/  factory presets (JSON)
tests/      Catch2 DSP test suite
cmake/      custom CMake helpers (embedded asset generator)
```

## License

GPL-3.0-only — see [LICENSE](LICENSE). JUCE is used under its GPLv3 terms.