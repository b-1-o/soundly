# Soundly

Soundly is a native Linux system-wide audio enhancer for PipeWire and WirePlumber.

## Current implementation

- Native PipeWire virtual sink implemented with `pw_stream` and `media.class=Audio/Sink`.
- Processed playback stream targeting the previously selected physical audio device.
- Runtime and configured default-sink metadata updates through PipeWire's metadata API.
- Per-stream `target.node` routing for active playback streams.
- Previous default-sink and per-stream target metadata restoration when Soundly is disabled cleanly.
- A lock-free single-producer/single-consumer audio ring buffer with underrun and overrun counters.
- 10-band peaking EQ (±12 dB), 90 Hz bass shaping, harmonic exciter, stereo width.
- Four-line stereo feedback-delay network for a dense plate-style reverb.
- RMS-based volume leveling, dynamic gain and a 0.75 ms look-ahead peak limiter.
- Smooth EQ coefficient and effect-parameter transitions.
- DSP sample-rate configuration follows the PipeWire negotiated audio rate (22.05–192 kHz).
- Balanced, Music, Spatial, Bass, Gaming and Cinema presets.
- Persistent user settings.

The DSP is original Soundly code. It is not a copy of FXSound's implementation.

## Build dependencies

On CachyOS / Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-declarative pipewire
```

Make sure PipeWire and a session manager such as WirePlumber are running:

```bash
systemctl --user status pipewire wireplumber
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

## Audio routing and recovery

Soundly creates a PipeWire `Audio/Sink` virtual node, routes current application playback streams to it through WirePlumber's `target.node` metadata, and creates a second native PipeWire output stream connected to the original physical sink.

When disabled normally, it restores the previous per-stream targets and the previous runtime/configured default sink metadata. The physical DAC itself is never reconfigured.

If Soundly is terminated unexpectedly, PipeWire removes its client streams and virtual sink when the client connection disappears. WirePlumber can then re-evaluate the missing default node and fall back to an available physical sink; this crash-recovery behavior must still be verified on a live CachyOS/WirePlumber session. A clean shutdown explicitly restores the original metadata.

## Testing status

CI builds and runs DSP tests on Arch Linux. CI does not provide a live desktop PipeWire graph or physical DAC, so system routing, native client coverage, underruns, latency and device handoff must be tested on a real CachyOS session before calling the backend production-ready.

## Project structure

- `src/audio/DspProcessor.*` — real-time DSP, sample-rate configuration and look-ahead limiter.
- `src/audio/PipeWireBackend.*` — native PipeWire virtual sink, output stream, metadata routing and audio counters.
- `src/AudioController.*` — UI controls, presets and settings persistence.
- `qml/Main.qml` — desktop interface.
- `tests/dsp_smoke.cpp` — multi-rate DSP safety test.

## License

The Soundly implementation is original code. It does not bundle or copy the FXSound DSP source.
