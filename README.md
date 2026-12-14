# Soundly

Soundly is a native Linux system-wide audio enhancer. It routes desktop audio through a dedicated processing engine and sends the processed signal to the user's original output device.

**Target:** CachyOS / Arch Linux, PipeWire with its PulseAudio compatibility server.

## Current status

The repository is being bootstrapped. The first milestone is a working end-to-end audio route:

`applications -> Soundly virtual sink -> DSP -> original output device`

The initial engine includes a 10-band peaking EQ, bass shaping, harmonic exciter, stereo width, ambience, master gain and a safety peak limiter. DSP controls are implemented locally; the project does not depend on EasyEffects or third-party effect hosts.

## Build dependencies

On CachyOS / Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-declarative pipewire pipewire-pulse libpulse
```

Make sure PipeWire and `pipewire-pulse` are running:

```bash
systemctl --user status pipewire pipewire-pulse
```

## Build

```bash
git clone https://github.com/b-1-o/soundly.git
cd soundly
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/soundly
```

## Audio routing and safety

Soundly creates a temporary virtual sink while enabled, remembers the previous default output, routes desktop streams through the processing engine and restores the previous default on shutdown. The original physical output is never removed or reconfigured.

The initial backend uses the PulseAudio protocol exposed by PipeWire (`pipewire-pulse`) because it provides a stable way to create a virtual sink and connect capture/playback streams. Native PipeWire graph management can replace this adapter later without changing the DSP API.

If startup fails, Soundly should leave the existing audio route untouched and show a clear error.

## Project structure

- `src/audio/DspProcessor.*` — real-time, allocation-free DSP.
- `src/audio/PulseAudioBackend.*` — virtual sink, capture, processing and output.
- `src/AudioController.*` — UI-facing controls and presets.
- `qml/Main.qml` — desktop interface.

## License

The Soundly implementation is original code. It does not bundle or copy the FXSound DSP source.
