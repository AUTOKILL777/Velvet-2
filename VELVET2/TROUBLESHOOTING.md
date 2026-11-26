# VELVET-2 troubleshooting

## The plug-in does not appear in the DAW

* **macOS VST3**: copy `Velvet-2.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and
  restart the host, or rescan plug-ins in the host's preferences.
* **macOS AU**: copy `Velvet-2.component` to
  `~/Library/Audio/Plug-Ins/Components/`, run `killall -9 AudioComponentRegistrar`
  and restart the host. Check with `auval -v aufx Vlv2 Vlvt`.
* **Windows**: the bundle must be a folder named `Velvet-2.vst3` containing
  `Contents\x86_64-win\Velvet-2.vst3`. Copy it to
  `C:\Program Files\Common Files\VST3\`.
* **Linux**: copy the bundle to `~/.vst3/`.
* If the host caches a plug-in list, force a full rescan. Some hosts require
  the "scan plug-ins on startup" option or a VST3 folder re-add.

## macOS blocks the plug-in ("cannot be opened because the developer cannot be verified")

Development builds are unsigned. Either allow the bundle in System Settings →
Privacy & Security, or sign it:

```bash
codesign --force --deep --sign - "Velvet-2.vst3"
codesign --force --deep --sign - "Velvet-2.component"
```

For distribution, sign with a Developer ID and notarise.

## No sound / silence

* Check `MIX` — at 0 % you hear the dry signal only; the plug-in never mutes.
* Check `OUTPUT` and `GAIN`; both are in dB and can be set to −24 dB.
* Input above 0 dBFS is allowed; the internal headroom setting controls how
  clean the colouration stays.
* If `Peak Reduction` is at 100 % and Limit mode is on, heavy reduction is
  normal — up to 40 dB.

## The compressor feels too slow or too fast

* `OPTICAL RESPONSE` shapes the attack/release character (advanced panel).
* `RELEASE` (Release Character) makes recovery tighter or longer without
  replacing the program-dependent algorithm.
* The meter's `BALLISTICS` control changes the needle only, not the audio.

## Too much distortion / not enough colour

* Default `COLOR` is 25 % and intentionally subtle (hardware spec: < 0.35 %
  THD). Raise `COLOR` and `TUBE DRIVE` for more density.
* `HEADROOM` reduces saturation for hot signals; 24 dB is the cleanest.
* Turn `ANALOG` off for a fully clean, digital path (Color 0 is also
  transparent).

## High CPU usage

* Oversampling at 8× is roughly four times the load of 2×. Use 2× for mixing
  and 4×/8× for printing.
* Oversampling only affects the engine, not the metering or the editor.
* The editor repaints the meter at 30 Hz; closing the window stops that cost in
  most hosts.

## Names/presets missing after moving machines

User presets live outside the plug-in bundle:

* macOS: `~/Library/Application Support/Velvet Audio Labs/Velvet-2/Presets`
* Windows: `%APPDATA%\Velvet Audio Labs\Velvet-2\Presets`
* Linux: `~/.config/Velvet Audio Labs/Velvet-2/Presets`

Copy that folder. `favorites.txt` is stored beside the presets.

If the folder is not writable, saving a preset fails with a message; fix the
permissions or run the host with a user that can write to its Application Data
directory.

## Session does not restore settings

State is stored as ValueTree XML through `getStateInformation`. If a host
remembers only some values, make sure the session was saved after the change
and that the host is not restoring a "default" preset on load. A/B state and
the last preset name are saved with the parameters.

## Build errors

* **`X11/Xlib.h: No such file or directory` (Linux)** — install the dev
  packages listed in BUILD.md (`libx11-dev libxext-dev libxinerama-dev
  libxrandr-dev libxcursor-dev libxcomposite-dev libfreetype-dev
  libfontconfig1-dev`). JUCE's helper tool (`juceaide`) is built during
  configure and needs them too.
* **`ALSA`/`snd_*` unresolved (Linux standalone)** — install `libasound2-dev`.
  The VST3 does not need it.
* **`createPluginFilter` unresolved** — the project defines it in
  `Source/PluginProcessor.cpp`; if you split the sources, keep that file in the
  target.
* **AU compile errors on macOS** — make sure you are building with Xcode's SDK,
  not a partial toolchain.
* **CMake cannot download JUCE** — set `FETCHCONTENT_SOURCE_DIR_JUCE` to a local
  JUCE 8.0.15 checkout.

## Host reports a "mis-matched parameter IDs" warning

The build defines `JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING` because
VELVET-2 has no legacy VST2 release. If you later ship a VST2 version, review
the JUCE documentation for `JUCE_VST3_CAN_REPLACE_VST2` before changing it.

## Reporting a problem

Include the host name/version, OS, plug-in format, sample rate and buffer size,
the preset (if any), and whether the issue happens with Analog off and
oversampling Off. That isolates DSP, colouration and host-integration issues
quickly.
