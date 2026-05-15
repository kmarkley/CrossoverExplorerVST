# CrossoverExplorerVST

A VST3 plugin for quickly auditioning speaker and subwoofer combinations at various crossover points.

Intended use is to allow easy measurement of various crossover canfigurations while planning/designing convolution filters.

Although it's possible to use this plugin as an alwyas-on crossover matrix, better practice is to replicate settings in  convolver filter configurations, avoiding the need to manually update crossover settings when switching between configurations.

Designed for use on a Raspberry Pi. Untested on other platforms.

## What it does

- **8-channel in / 8-channel out** — route any input to any output via a matrix mixer
- **Matrix mixer** — each input→output cell has an enable toggle and a gain control (−24 to +6 dB)
- **Per-output crossover filter** — choose independently for each output:
  - **Low Pass** — 4th-order Linkwitz-Riley LP (two cascaded Butterworth biquads)
  - **All Pass** — 2nd-order allpass at Q = √2/2, phase-matched to LP + HP sum
  - **High Pass** — 4th-order Linkwitz-Riley HP
- **Single crossover frequency** — 20–200 Hz, shared across all outputs
- **Bypass** — hard passthrough, no processing
- **Editable channel names** — double-click any input or output label to rename; names are saved with the session

## Target platform

Raspberry Pi (Linux ARM), tested with JUCE 7. VST3 only.

## Building

### Prerequisites

- CMake ≥ 3.22
- A C++17 compiler (`g++` ≥ 9 on Raspberry Pi OS)
- JUCE (added as a Git submodule)

```bash
# 1. Clone the repo (with JUCE submodule)
git clone --recurse-submodules https://github.com/kmarkley/AutoUpmix.git
cd AutoUpmix

# 2. Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# 3. Build
cmake --build build --config Release -j$(nproc)
```

The compiled `.vst3` bundle appears under `build/AutoUpmix_artefacts/Release/VST3/`.

### Installing on Raspberry Pi

Copy the `.vst3` bundle to the VST3 search path used by host:

```bash
cp -r build/AutoUpmix_artefacts/Release/VST3/AutoUpmix.vst3 ~/.vst3/
```

Then rescan plugins in host.

---

## Adding JUCE as a Submodule

If you cloned without `--recurse-submodules`:

```bash
git submodule add https://github.com/juce-framework/JUCE.git JUCE
git submodule update --init --recursive
```

---

## Project Structure

```
CrossoverExplorerVST/
├── CMakeLists.txt          ← build system
├── Source/
    ├── Filters.h           ← biquad generation
│   ├── PluginProcessor.h   ← audio engine (signal detection, upmix matrix)
│   ├── PluginProcessor.cpp
│   ├── PluginEditor.h      ← UI
│   └── PluginEditor.cpp
├── JUCE/                   ← JUCE submodule (not committed, see above)
├── .gitignore
└── README.md
```

---

## License

GPL v3 — see `LICENSE` for details. This project links against JUCE, which is licensed under the GNU General Public License v3.
