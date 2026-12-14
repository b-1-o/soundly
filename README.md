# Soundly

Soundly is a native Linux system-wide audio enhancer for PipeWire and WirePlumber.

## Current implementation

The compact desktop panel uses the dark navy and blue-violet glass palette from the BioHub desktop design.

- Native PipeWire virtual sink implemented with `pw_stream` and `media.class=Audio/Sink`.
- Processed playback stream targeting the previously selected physical audio device.
- Runtime and configured default-sink metadata updates through PipeWire's metadata API.
- Per-stream `target.object` metadata routing for active playback streams (the current WirePlumber mechanism).
- Previous default-sink and per-stream target metadata restoration when Soundly is disabled cleanly.
- Recovery logic for a stale Soundly default left behind after an earlier process disappears: it selects an available physical sink rather than treating the missing virtual sink as a usable output.
- A lock-free single-producer/single-consumer float ring buffer with bounded capacity (2048 stereo frames at 48 kHz).
- Separate counters for underrun frames, overrun frames and PipeWire buffer-starvation events.
- 10-band peaking EQ (±12 dB), a broad low-shelf bass stage with harmonic enhancement, and a high-shelf clarity stage with harmonic excitation.
- Adjustable stereo width and a four-line stereo feedback-delay network for spatial ambience.
- RMS-based volume leveling, dynamic gain and a 0.75 ms look-ahead peak limiter.
- Ready-made General, Music, Movies, Gaming, Bass Boost, Deep Bass, Podcast, Vocal Boost, Treble Boost, Night Mode, Spatial, Enhanced and Flat profiles with output headroom.
- Smooth EQ coefficient and effect-parameter transitions.
- DSP rate follows the virtual sink's negotiated rate (22.05–192 kHz); output device rate is tracked separately.
- Persistent preset selection, including migration from the old Balanced/Bass/Cinema names.
- Persistent user settings.
- System-tray integration with Open, Enable/Disable and Quit actions; closing the window hides it while audio continues.
- Optional `--background` launch to start hidden in the tray when a StatusNotifier host is available.

The real-time DSP and native PipeWire routing remain original Soundly code. Preset design is inspired by the open-source FXSound for Linux project; attribution and its MIT license are included in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Build dependencies

On CachyOS / Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-declarative pipewire
```

Make sure PipeWire and a session manager such as WirePlumber are running:

```bash
systemctl --user status pipewire wireplumber
```

## Install as a desktop application

On CachyOS/Arch, install the build dependencies once:

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-declarative pipewire
```

Then, from the cloned repository, run the user installer:

```bash
bash scripts/install-user.sh
```

This builds and tests Soundly, installs the executable to `~/.local/bin`, installs its icon, and registers a desktop entry at `~/.local/share/applications/soundly.desktop`. The generated desktop entry contains an absolute executable path and `Terminal=false`.

After installation, open Noctalia Launcher with **Super+Space**, type **Soundly**, and launch it like any other desktop application. No terminal is needed. The launcher scans standard XDG application directories, including `~/.local/share/applications`.

To update Soundly later, pull the latest repository changes and run the same installer again.

### Floating window on Hyprland 0.56+

Hyprland uses a tiling layout by default. A normal Qt window size does not make it float, so add this rule to your `~/.config/hypr/hyprland.lua` (or to the Lua window-rules module loaded by it):

```lua
hl.window_rule({
    name = "soundly-floating-window",
    match = { class = "^soundly$" },
    float = true,
    size = { 476, 660 },
    center = true,
    fullscreen_state = "0 0",
    suppress_event = "maximize",
})
```

Then run `hyprctl reload`. Soundly sets its Wayland desktop-file identity to `soundly`, matching the installed `soundly.desktop`. To confirm the actual window identity after launching, run `hyprctl activewindow`; its class should be `soundly`. If your environment reports a different class, use that exact value in the rule's `match.class` expression.

## Desktop integration

Soundly uses Qt's native system tray integration. On Linux, a desktop panel or window manager must provide a D-Bus StatusNotifierItem host (for example, a panel with a tray enabled). Closing the window hides it instead of quitting; use **Quit Soundly** from the tray menu to stop processing and restore the original audio route. Launch with `soundly --background` to start hidden when a tray host is available. If no tray host is detected, the normal close action exits the application.

## Audio routing and recovery

Soundly creates a PipeWire `Audio/Sink` virtual node, routes current application playback streams to it through WirePlumber's per-stream `target.object` metadata, and creates a second native PipeWire output stream connected to the original physical sink. The runtime and configured default-sink metadata are also switched while Soundly is active, so newly created application streams follow the virtual sink.

When disabled normally, Soundly restores the previous per-stream targets and the previous runtime/configured default-sink metadata. The physical DAC itself is never reconfigured.

If Soundly is terminated unexpectedly, PipeWire removes its client streams and virtual sink when the client connection disappears. WirePlumber can re-evaluate the missing target and choose an available device. On the next Soundly start, a stale default pointing to a missing Soundly node is detected and replaced with an available physical sink as the recovery target. This still requires validation on a live CachyOS/WirePlumber session; desktop policies and other audio managers can affect routing.

## Testing status

GitHub Actions builds the application on Arch Linux and runs DSP safety tests across 22.05, 44.1, 48, 88.2, 96, 176.4 and 192 kHz, including sample-rate changes while processing. It also checks that bass and clarity processing measurably alter low- and high-frequency test tones relative to the flat signal.

CI does **not** provide a logged-in desktop PipeWire graph or physical DAC. Therefore, system-wide routing, per-application behavior, clean/crash recovery, output latency and underrun/overrun behavior are not yet hardware-verified. Follow [the real-device test checklist](docs/REAL_DEVICE_TEST.md) on CachyOS before treating this as a daily-use audio processor.

## Project structure

- `src/audio/DspProcessor.*` — real-time DSP, sample-rate configuration and look-ahead limiter.
- `src/audio/PipeWireBackend.*` — native PipeWire virtual sink, output stream, metadata routing and audio counters.
- `src/AudioController.*` — UI controls, presets and settings persistence.
- `qml/Main.qml` — compact native desktop interface.
- `tests/dsp_smoke.cpp` — multi-rate DSP safety test.

## License

The Soundly implementation is original code. It does not bundle or copy the FXSound DSP source.
