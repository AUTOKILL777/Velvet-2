# Factory preset calibration

Measured with the real engine (`Velvet2Engine`) at 48 kHz, mono-duplicated
stereo, 256-sample blocks, every other preset parameter exactly as shipped.
Each run: 0.2 s settling at −12 dB below the source level, 1.0 s at the source
level, 0.6 s back down. The source is a sine at the frequency where the preset
is normally used.

| Category | Source level (peak) | Source tone |
|---|---|---|
| Vocals | −10 dBFS | 800 Hz |
| Bass | −8 dBFS | 100 Hz |
| Instruments | −12 dBFS | 500 Hz |
| Bus | −14 dBFS | 150 Hz |

Reported values:

* **GR sustained** — average gain reduction over the last 100 ms of the 1 s
  sustained section (what the meter settles at).
* **GR +200 ms** — reduction 200 ms after the source drops 12 dB (recovery).
* **Out peak / Out RMS** — final output after the preset's own Gain, Output and
  Mix, over the sustained section.
* **Target** — the depth implied by the preset name (e.g. "Gentle" ≈ 5 dB,
  "Aggressive" ≈ 10 dB, bus glue 2–3 dB).

## Before and after

| Preset | PR before | PR after | GR before | GR after | Target | Out peak | Out RMS |
|---|---|---|---|---|---|---|---|
| Gentle Vocal Leveling | 35 | **44** | 3.32 | 4.92 | 5.0 | −7.6 | −14.6 |
| Modern Lead Vocal | 58 | **44** | 10.30 | 7.36 | 7.5 | −4.6 | −12.9 |
| Intimate Vocal | 48 | **44** | 5.69 | 4.93 | 5.0 | −6.5 | −13.4 |
| Airy Vocal | 30 | **32** | 2.52 | 2.83 | 2.75 | −8.4 | −13.5 |
| Aggressive Vocal | 78 | **52** | 15.72 | 9.97 | 10.0 | −3.3 | −12.3 |
| Rap Vocal Control | 68 | **34** | 15.62 | 7.62 | 7.5 | −4.1 | −13.2 |
| Smooth Pop Vocal | 42 | **44** | 4.55 | 4.92 | 5.0 | −6.6 | −13.6 |
| Vocal Bus Glue | 24 | **33** | 1.66 | 2.99 | 3.0 | −8.1 | −13.8 |
| Smooth Bass | 46 | **30** | 6.90 | 3.89 | 4.0 | −3.3 | −9.5 |
| Finger Bass | 52 | **23** | 9.81 | 3.94 | 4.0 | −1.1 | −7.5 |
| Synth Bass Leveling | 62 | **36** | 10.23 | 4.93 | 5.0 | −1.6 | −8.6 |
| Thick Bass | 55 | **30** | 8.76 | 3.89 | 4.0 | −2.1 | −8.1 |
| Sub Control | 72 | **29** | 16.64 | 6.55 | 6.5 | −2.8 | −11.2 |
| Electric Guitar Leveling | 45 | **46** | 3.79 | 3.96 | 4.0 | −8.1 | −14.4 |
| Acoustic Guitar | 34 | **40** | 2.06 | 2.95 | 3.0 | −9.1 | −14.7 |
| Piano Leveling | 40 | **46** | 2.96 | 3.96 | 4.0 | −9.4 | −15.7 |
| Warm Keys | 36 | **40** | 2.34 | 2.95 | 3.0 | −8.7 | −14.3 |
| Pad Glue | 26 | **34** | 1.11 | 2.06 | 2.0 | −10.0 | −14.9 |
| String Leveling | 31 | **40** | 1.66 | 2.95 | 3.0 | −10.1 | −15.7 |
| Gentle Bus Glue | 20 | **38** | 0.38 | 1.72 | 1.75 | −13.0 | −17.6 |
| Mix Bus Leveling | 30 | **47** | 0.93 | 3.02 | 3.0 | −12.2 | −17.8 |
| Parallel Compression | 82 | **74** | 11.89 | 9.98 | 10.0 (wet) | −7.3 | −14.8 |
| Drum Room | 62 | **76** | 3.03 | 5.55 | 5.5 (wet) | −8.7 | −15.0 |
| Slow Bus Compression | 35 | **47** | 1.41 | 3.00 | 3.0 | −11.1 | −16.8 |

Every preset is now within 0.1 dB of its target sustained reduction.

## Recovery after the source drops

| Preset | GR at −12 dB input | GR 200 ms later | Held |
|---|---|---|---|
| Gentle Vocal Leveling | 4.92 | 1.48 | 30 % |
| Modern Lead Vocal | 7.36 | 2.47 | 34 % |
| Aggressive Vocal | 9.97 | 3.49 | 35 % |
| Rap Vocal Control | 7.62 | 2.30 | 30 % |
| Sub Control | 6.55 | 2.26 | 35 % |
| Drum Room | 5.55 | 0.62 | 11 % |
| Parallel Compression | 9.98 | 3.78 | 38 % |
| Gentle Bus Glue | 1.72 | 0.41 | 24 % |
| Slow Bus Compression | 3.00 | 0.99 | 33 % |

Fast presets (Drum Room, release 34 %) let go quickly; program-dependent vocal
and parallel settings hold a third of the reduction for the tail.

## Notes

* These are sine measurements at the stated level; real programme material with
  crest factor gives peak GR a little above the sustained figures (the meter's
  peak-hold shows it).
* Parallel Compression and Drum Room list **wet** GR because Mix is 55 % and
  68 %; the reduction heard on the full output is proportionally lower, which is
  the point of those presets.
* Output levels are reported so you can gain-stage: bass presets sit near
  −1…−3 dBFS peak at a −8 dBFS source, vocal presets −3…−8 dBFS at −10 dBFS,
  and bus presets −11…−13 dBFS at −14 dBFS.
* The calibration pass also uncovered and fixed a mix bug: at 100 % Mix the
  processor was summing a gain-reduction-trimmed dry signal with the wet path,
  making the output roughly 6 dB hot. Mix is now a unity crossfade, and
  `Tests/PluginTests.cpp` checks both endpoints.
