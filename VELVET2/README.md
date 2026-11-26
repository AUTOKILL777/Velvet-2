# VELVET-2 — Optical Leveling Amplifier

VELVET-2 is a studio compressor plug-in built around a behavioural model of a
classic electro-optical leveling amplifier. It is not a generic digital
compressor with vintage styling: the gain-reduction element is a photoresistor
model with progressive attack, a charge-dependent multi-stage release and a
gain-reduction curve that compresses and then flattens into limiting, as
described in the original hardware manuals.

Manufacturer (fictional): **Velvet Audio Labs**
Formats: **VST3**, **AU** (macOS), **Standalone**
Plug-in categories: Dynamics / Compressor / Analog / Vintage / Vocal Processing

---

## 1. What it does

* Program-dependent optical gain reduction with up to 40 dB range
* Compress and Limit (slope) modes
* Peak Reduction drives the lamp; Gain is independent makeup
* Input / Output trim, latency-compensated parallel Mix
* Stereo linking from dual-mono to fully linked
* Detector sidechain high-pass (20–500 Hz)
* Independent tube, transformer and output-stage colouration with oversampling
* Optional, very quiet analogue noise and hum
* Calibrated moving-coil VU meter with Gain Reduction / Output / Input modes
* 24 factory presets in four categories, user presets, favourites, search
* A/B comparison, undo/redo, full automation and session state restore

## 2. Signal flow

```
INPUT
  → INPUT TRIM
  → SIDECHAIN HPF (detector path only)
  → OPTICAL DETECTOR  (peak/RMS hybrid, stereo linked)
  → PROGRAM-DEPENDENT GAIN REDUCTION  (multi-stage optical model)
  → COMPRESSION / LIMITING CURVE
  → OPTICAL GAIN SMOOTHING
  → [OVERSAMPLED] TUBE → TRANSFORMER → OUTPUT STAGE
  → MAKEUP GAIN
  → PARALLEL MIX  (dry path delayed by the oversampler latency)
  → OUTPUT LEVEL
  → METERING
```

The dry path is delayed by exactly the reported latency, so parallel
compression never combs. Mix is a unity-gain crossfade between that aligned dry
signal and the wet path, so 100 % is pure wet and 0 % is pure dry.

## 3. Project layout

```
VELVET2/
├── CMakeLists.txt              JUCE 8.0.15 via FetchContent, VST3/AU/Standalone
├── Source/
│   ├── PluginProcessor.*       host wrapper, oversampling, mix, state, A/B
│   ├── PluginEditor.*          resizable editor, look and feel, tooltips
│   ├── Parameters.*            stable parameter IDs, ranges, formatting
│   ├── DSP/                    JUCE-free audio engine
│   │   ├── Velvet2Engine.*     the whole wet signal path
│   │   ├── OpticalDetector.h   lamp/cell ballistics, program-dependent release
│   │   ├── OpticalCompressor.h detector + law + ballistics
│   │   ├── CompressionCurve.h  compression → limiting static law
│   │   ├── LevelDetector.h     peak / RMS / hybrid energy detector
│   │   ├── TubeModel.h         asymmetric valve saturation
│   │   ├── TransformerModel.h  low-band iron saturation
│   │   ├── OutputStage.h       gentle output-stage saturation
│   │   ├── SidechainFilter.h   2nd-order detector high-pass
│   │   ├── Metering.h          needle ballistics + atomics for the UI
│   │   └── VelvetMath.h        helpers, fast tanh, deterministic noise
│   ├── Presets/                factory bank and preset manager
│   └── UI/                     theme, look and feel, knob, meter, panels
└── Tests/
    ├── DSPTests.cpp            engine tests (plain C++17, no JUCE)
    ├── PluginTests.cpp         headless AudioProcessor tests
    └── add_plugin_tests.cmake  registers the plug-in test target
```

The DSP core contains no JUCE types. That keeps it testable, portable and free
of UI or host dependencies; `Velvet2Engine` can be compiled into any host.

## 4. Building

Requirements: CMake ≥ 3.22, a C++17 compiler, and (Linux) the usual JUCE
dependencies. JUCE is downloaded automatically.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

macOS builds VST3, AU and Standalone; Windows builds VST3 and Standalone;
Linux builds VST3 and Standalone.

See [BUILD.md](BUILD.md) for platform details, options and test commands, and
[TROUBLESHOOTING.md](TROUBLESHOOTING.md) if a host does not see the plug-in.

## 5. Controls

| Control | Range | Default | Notes |
|---|---|---|---|
| Peak Reduction | 0–100 % | 35 % | Depth and breakaway point of optical reduction |
| Gain | −24…+36 dB | 0 dB | Clean makeup, independent of Peak Reduction |
| Mode | Compress / Limit | Compress | Limit flattens the curve earlier |
| Input | −24…+24 dB | 0 dB | Drives the optical circuit and colour |
| Output | −24…+24 dB | 0 dB | Final level, after the mix |
| Mix | 0–100 % | 100 % | Parallel blend, latency compensated |
| Analog | on/off | on | Tube, transformer and output-stage colour |
| Color | 0–100 % | 25 % | Harmonic density; default is subtle |
| Stereo Link | 0–100 % | 100 % | 0 % dual mono, 100 % fully linked |
| SC HPF | on/off | off | Detector-only high-pass |
| SC Freq | 20–500 Hz | 90 Hz | Sidechain filter frequency |
| Optical Response | 0–100 % | 50 % | Attack/release character of the cell |
| Release Character | 0–100 % | 50 % | Tight vs. long recovery, without replacing the program-dependent law |
| Knee | 0–24 dB | 8 dB | Soft-knee width |
| Detector | Peak / RMS / Hybrid | Hybrid | Energy detection style |
| Tube Drive | 0–100 % | 30 % | Extra push into the valve stage |
| Transformer | 0–100 % | 25 % | Low-band iron density |
| Noise | on/off | off | Analogue noise and hum |
| Noise Amt / Hum Amt | 0–100 % | 10 / 5 % | Very quiet by design |
| Oversampling | Off / 2× / 4× / 8× | 2× | Nonlinear stages only |
| Headroom | 6 / 12 / 18 / 24 dB | 12 dB | Internal headroom before saturation |
| Ballistics | Slow / Medium / Fast | Medium | Meter needle damping |
| Meter | GR / Output / Input | GR | VU meter mode |

Every parameter is automatable, has a stable ID, a formatted value string and a
tooltip. Knobs support drag, mouse wheel, double-click reset and right-click
value entry.

## 6. Presets

Factory bank (24):

* **Vocals** — Gentle Vocal Leveling, Modern Lead Vocal, Intimate Vocal,
  Airy Vocal, Aggressive Vocal, Rap Vocal Control, Smooth Pop Vocal,
  Vocal Bus Glue
* **Bass** — Smooth Bass, Finger Bass, Synth Bass Leveling, Thick Bass,
  Sub Control
* **Instruments** — Electric Guitar Leveling, Acoustic Guitar, Piano Leveling,
  Warm Keys, Pad Glue, String Leveling
* **Bus** — Gentle Bus Glue, Mix Bus Leveling, Parallel Compression,
  Drum Room, Slow Bus Compression

User presets are stored as XML in:

* macOS: `~/Library/Application Support/Velvet Audio Labs/Velvet-2/Presets`
* Windows: `%APPDATA%\Velvet Audio Labs\Velvet-2\Presets`
* Linux: `~/.config/Velvet Audio Labs/Velvet-2/Presets`

Peak Reduction in every preset was calibrated against measured gain reduction at
representative source levels; the before/after numbers are in
[PRESET_CALIBRATION.md](PRESET_CALIBRATION.md).

Favourites live beside them in `favorites.txt`. Session state (all parameters
plus the current preset name and A/B slot) is stored through the host using
ValueTree XML.

## 7. Testing

`Tests/DSPTests.cpp` is a standalone C++17 program — no JUCE, no host:

```bash
cmake -S Tests -B build-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests
./build-tests/velvet2_tests
```

It covers the static curve (monotonicity, continuity, 40 dB bound), silence and
denormal input, compression depth, leveling, program-dependent release,
attack character, stereo linking, sidechain HPF, gain staging, THD of the
colouration, sample rates 44.1–192 kHz, rapid automation, 384 kHz operation,
noise determinism, the manual-derived hardware targets, and performance.

`Tests/PluginTests.cpp` (opt-in with `-DVELVET2_BUILD_PLUGIN_TESTS=ON`)
instantiates the real `AudioProcessor` and verifies
parameter registration, latency reporting, gain reduction, makeup gain, state
save/restore, preset navigation, A/B switching, rapid automation with
oversampling changes, mono/stereo layout rules, and every supported sample rate
and buffer size.

### Verified results on the development machine (Linux, GCC 13, Release)

* Engine test suite: **9,749 checks, 0 failures**
* Plug-in test app (real `AudioProcessor`, headless): **49 checks, 0 failures**,
  including unity-gain checks at 0 % and 100 % Mix
* ASan + UBSan run of the engine suite (instrumented build, throughput budget
  relaxed for instrumentation): no memory, leak, overflow or UB reports
* Engine throughput: **34–78× real time** on this shared VM (stereo 96 kHz,
  analogue colour on, no oversampling); the suite requires ≥ 20×
* Full CMake build produces a working **VST3 bundle** and **Standalone**
  application (Linux). The AU target is macOS-only and was not built here.

## 8. Design notes

See [DSP.md](DSP.md) for the optical model, the compression/limiting law, the
colouration stages and the metering ballistics, including how the values were
matched to the published hardware specifications.

## 9. Branding and assets

All artwork is original and drawn procedurally with JUCE vector graphics:
faceplate, brushed metal, knobs, switches, VU dial, needle, lamps and the
VELVET-2 wordmark. No third-party plug-in artwork, logos or copyrighted assets
are included. VELVET-2 is an independent product of the fictional Velvet Audio
Labs and is not affiliated with any hardware manufacturer.

## 10. Known limitations

* AU is built only on macOS (Apple's Audio Unit SDK requirement). It has not
  been built or validated in this Linux environment.
* In-DAW validation (FL Studio, Ableton Live, Logic Pro, Reaper) and plug-in
  scanning were not possible in the cloud build environment; the processor has
  been verified headlessly instead (49 checks via the real AudioProcessor).
* The editor has been compiled against JUCE 8.0.15 and drawn entirely with
  vectors, but its appearance has not been visually reviewed in this
  environment (no display).
