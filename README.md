# VELVET-2

Optical leveling amplifier plug-in (VST3 / AU / Standalone), built with JUCE 8.
The DSP engine is modelled on the published behaviour of the classic
Teletronix LA-2A: program-dependent optical release, a compression region that
flattens into limiting, up to 40 dB of gain reduction, and deliberately subtle
valve/transformer colouration.

Prebuilt Linux x86_64 binaries are attached to the [releases](../../releases)
page:

- `Velvet-2-Linux-VST3.zip` - VST3 bundle (`Velvet-2.vst3`)
- `Velvet-2-Linux-Standalone` - standalone application
- `SHA256SUMS.txt` - checksums

Linux requirements: a VST3 host (Bitwig, Reaper, Ardour, ...) and an X11/
Wayland desktop for the editor. Unpack the VST3 bundle to `~/.vst3/`.

Source, build instructions, DSP notes and preset calibration are documented in
the project tree (`VELVET2/README.md`, `VELVET2/BUILD.md`, `VELVET2/DSP.md`,
`VELVET2/PRESET_CALIBRATION.md`).
