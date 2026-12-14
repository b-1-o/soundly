# Real-device test checklist (CachyOS)

This checklist is for validating the native PipeWire backend on an actual desktop session. GitHub CI only proves compilation and DSP unit/smoke tests; it cannot prove your desktop audio graph, USB DAC, games or real-time latency.

## 1. Record the baseline

Before enabling Soundly, confirm the normal output and session manager:

```bash
wpctl status
wpctl get-volume @DEFAULT_AUDIO_SINK@
pw-metadata -n default
pw-cli ls Node
```

Note the default sink name/ID and current volume. Do not remove or disable the physical USB DAC.

## 2. Build the current branch

```bash
git pull --ff-only
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run `./build/soundly` from a terminal so startup messages are visible.

## 3. Enable and inspect routing

Enable Soundly from its main window. In a second terminal:

```bash
wpctl status
pw-cli ls Node
pw-metadata -n default
```

Expected graph:
- A node named `soundly_virtual`, with media class `Audio/Sink`.
- A Soundly output playback stream attached to the original physical DAC.
- Playback streams from applications are targeted at the Soundly sink.
- The default audio sink metadata points to Soundly while processing is enabled.

Check the GUI telemetry. Record DSP rate, output rate, underrun frames, overrun frames and buffer-starvation events.

## 4. Application coverage

Test these separately, checking that audio remains audible and is processed:
- Brave: a YouTube video and a browser tab using audio.
- A native music player.
- A desktop notification/system sound.
- A game or other low-latency application.

Some applications can create more than one stream; verify all relevant streams move to Soundly. Direct ALSA hardware access or devices outside the PipeWire graph are not expected to be captured by this virtual-sink route.

## 5. Enable/disable and recovery

- While audio is playing, turn Soundly off. The original physical default must be restored and playback should continue without requiring a reboot.
- Turn Soundly on again, then off again.
- With Soundly enabled, close the application normally and verify recovery.
- For crash-recovery testing, first save your work and close other audio sessions. Terminate Soundly only during a controlled test, then inspect `wpctl status` and `pw-metadata -n default`. The physical DAC should remain available, and a subsequent Soundly launch should reject a stale virtual default and select a physical sink.

Do not conduct crash tests during an important call, recording or game session.

## 6. Stability and latency

Play continuous audio for at least 10 minutes with several applications tested in turn. Watch the telemetry:
- Underrun frames should remain at zero or stop increasing after a startup transient.
- Overrun frames should remain at zero.
- Buffer-starvation events should not continuously increase.

Compare with Soundly off at the same volume and workload. Note any crackles, gaps, channel imbalance or noticeable delay. The current app reports counters; it does not yet provide a calibrated end-to-end latency measurement.

## 7. What to report

When reporting a result, include:
- CachyOS kernel and PipeWire/WirePlumber versions.
- USB DAC name as shown by `wpctl status`.
- DSP and output sample rates shown in Soundly.
- Which application was playing.
- Whether the stream appeared under Soundly in `wpctl status`.
- Before/after underrun, overrun and buffer-starvation counters.
- Whether disabling and re-enabling restored normal playback.

Never publish private device serial numbers or other personal identifiers from diagnostic output.
