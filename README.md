# Soundly

Soundly is a native Linux system-wide audio enhancer. It routes desktop audio through a dedicated processing engine and sends the processed signal to the user's original output device.

**Target:** CachyOS / Arch Linux, PipeWire with its PulseAudio compatibility server.

## Current implementation

- System-wide virtual output and return to the original physical sink.
- 10-band peaking equalizer (±12 dB).
- 90 Hz bass shaping.
- High-frequency harmonic exciter.
- Stereo width using mid/side processing.
- Short stereo ambience effect.
- RMS-based volume leveling.
- Dynamic output boost and peak control.
- Balanced, Music, Spatial, Bass, Gaming and Cinema presets.
- Persistent user settings.

The DSP is original Soundly code. It is not a port or a copy of FXSound's implementation.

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
ctest --test-dir build --output-on-failure
./build/soundly
```

## Audio routing and safety

Soundly creates a temporary virtual sink while enabled, remembers the current default output and moves active desktop streams through the virtual sink. Processed stereo audio is sent to the original physical output. Disabling Soundly restores the original default output and returns the streams it moved. The physical DAC is not reconfigured.

The current backend uses the PulseAudio protocol exposed by PipeWire (`pipewire-pulse`) to create the virtual sink and connect capture/playback streams. A native PipeWire graph backend can replace this adapter later without changing the DSP API.

If startup fails, Soundly reports the error and attempts to leave the existing audio route untouched. Audio routing must be tested on the target desktop before this prototype is considered production-ready.

## Project structure

- `src/audio/DspProcessor.*` — real-time DSP.
- `src/audio/PulseAudioBackend.*` — virtual sink, capture, processing and output.
- `src/AudioController.*` — UI controls, presets and settings persistence.
- `qml/Main.qml` — desktop interface.
- `tests/dsp_smoke.cpp` — DSP safety smoke test.

## License

The Soundly implementation is original code. It does not bundle or copy the FXSound DSP source.
