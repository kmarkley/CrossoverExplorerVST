# Crossover Explorer VST

A VST3 plugin for quickly auditioning speaker and subwoofer combinations at various crossover points.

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

### Dependencies (Raspberry Pi OS)

```bash
sudo apt install cmake git libasound2-dev libx11-dev libxrandr-dev \
  libxinerama-dev libxcursor-dev libxcomposite-dev libfreetype6-dev \
  libgl1-mesa-dev pkg-config
```

### Clone with submodules

```bash
git clone --recurse-submodules https://github.com/kmarkley/CrossoverExplorerVST
```

Or if you already cloned without submodules:

```bash
git submodule update --init
```

### Configure and build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
```

The built plugin is placed at:

```
build/CrossoverExplorer_artefacts/VST3/Crossover Explorer.vst3
```

Copy it to your VST3 search path, e.g. `~/.vst3/`.

## License

GPL-3.0 — see [LICENSE](LICENSE).
