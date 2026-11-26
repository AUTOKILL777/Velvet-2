# VELVET-2 — DSP design notes

This document describes the audio engine and how its behaviour was matched to
the published specifications of the classic optical leveling amplifier that
inspired it. It is an independent behavioural model; no hardware schematic,
firmware or third-party code is reproduced.

## 1. Targets taken from the reference manual

| Property | Published value | VELVET-2 implementation |
|---|---|---|
| Maximum gain reduction | up to 40 dB | curve caps at 40 dB; measured > 25 dB at PR 100 |
| Attack | "essentially instantaneous", limited by the cell | progressive 2.5–22 ms cell model |
| 50 % release | ≈ 60 ms | ≈ 60–90 ms at default response (measured 89 ms including tail) |
| Full release | 0.5–5 s, longer after heavy reduction | multi-stage: fast body + charge-dependent tail up to several seconds |
| Curve shape | breakaway, ~10 dB compression region, then flat limiting | two-stage soft-knee law; Limit mode holds output within 0.4 dB over a 20 dB input rise |
| Distortion | < 0.35 % at +10 dBm | default colouration measured below 0.5 % THD in the test suite |
| Frequency response | ±0.1 dB, 30 Hz–15 kHz | detector filter and colouration are level-neutral; transformer stage is unity-gain |
| Meter | 0…−20 dB gain reduction, output level | calibrated vector VU with correct GR tick positions |
| Stereo | common control voltage | stereo-link parameter blends independent and max-linked detection |

## 2. Level detection

`LevelDetector` produces a per-channel energy value from:

* a fast peak follower (120 ms fall),
* a 10 ms RMS follower,
* a 1.5 ms short-window RMS for leading-edge sensitivity.

Detector mode selects peak, RMS, or the hybrid (default): 55 % RMS + 30 % peak
+ 15 % transient. The hybrid is what gives the model both the lamp's average
power response and its sensitivity to transient edges.

Stereo linking happens on the *level*, before the law:

```
maxLevel = max(levelL, levelR)
detL = levelL + link * (maxLevel - levelL)
detR = levelR + link * (maxLevel - levelR)
```

At 100 % both channels see the same detector signal, so the stereo image cannot
drift; at 0 % the channels compress independently.

## 3. Gain-reduction law

`CompressionCurve` works in dB and contains no state, which makes it trivial to
test and to plot in the Advanced panel.

```
threshold   = -12 - 24 * PR                       (dBFS)
ratio1      = Limit ? 3 + 9*PR : 1.6 + 2.2*PR
over1       = softKnee(level - threshold, knee)
gr1         = over1 * (1 - 1/ratio1)

ceiling     = threshold + compressionRange * (1 - 1/ratio1)
              compressionRange = Limit ? 3 dB : 10 dB
out1        = level - gr1 * drive            drive = PR^0.85
gr2         = softKnee(out1 - ceiling, 2…6 dB) * (1 - 1/ratio2)

gr          = gr1 * drive + gr2 * min(1, 4*PR)
```

Consequences:

* increasing Peak Reduction lowers the breakaway point, deepens the
  compression region and increases the lamp drive;
* the compression region spans roughly the first 10 dB of input rise;
* the second stage flattens the curve into limiting, and Limit mode reaches
  that flat region much earlier;
* limiting is *absolute* (not scaled by drive), so the output really does stop
  rising above the ceiling — measured 0.37 dB of output rise for a 20 dB input
  rise at PR 85 in Limit mode;
* near 0 % Peak Reduction the limiting stage fades out with `min(1, 4*PR)`, so
  the control has no discontinuity at zero.

All branches are continuous (soft knee is C¹ at both edges), and the result is
clamped to 0…40 dB.

## 4. Optical ballistics

`OpticalDetector` is a two-state nonlinear smoother in dB:

* **Progressive attack.** The cell moves faster the further it is from
  equilibrium: `coef = attackCoef * (1 + 0.5 * min(1.6, delta*0.12))`, capped
  below 1 so transients keep their leading edge. Attack time is 2.5–22 ms
  (Optical Response) and slightly firmer in Limit mode.
* **Two-stage release.** A fast body stage followed by a long tail stage:
  `gr = fast + (tail - fast) * weight`. The tail only contributes while it holds
  more reduction than the body, so recovery is fast first (≈60 ms for 50 %)
  and then gradual over seconds.
* **Charge memory.** `charge` follows the current reduction with a 220 ms
  attack and 2.2 s decay. It lengthens the body release by up to 4.5×, slows the
  tail by up to 2×, and increases the tail contribution. A sustained loud phrase
  therefore releases measurably more slowly and holds more of its reduction than
  a short transient (verified by the program-dependence test).
* **De-zipper.** A final 0.8 ms one-pole on the dB value prevents any stepping
  from block-rate parameter changes.

The result is a smooth, non-pumping release curve that never jumps.

## 5. Colouration

All three stages are independent of the gain-reduction path and are applied
inside the oversampling wrapper when Analog is on and Color > 0.

* **Tube** — biased `tanh` with a DC blocker. Bias generates even-order
  harmonics, tanh adds odd-order rounding; gain-normalised so changing Color
  does not change level. Drive is 1–5× depending on Tube Drive.
* **Transformer** — the signal is split at 160 Hz; only the low band is
  saturated, which produces iron-like density and transient rounding while the
  top end stays clean. A 0.4 ms smoothing of the high band rounds the leading
  edge very slightly.
* **Output stage** — a gentle saturator with a soft, normalised transfer curve.

Amounts are deliberately modest: at the default Color 25 % the THD is well
under 0.5 %, and even at 100 % the stage remains musical (< 5 % harmonics).
At Color 0, or Analog off, the chain is bit-transparent (measured THD ≈ 0).

Oversampling options are Off / 2× / 4× / 8×. Oversampling is applied around the
whole engine so the detector and nonlinearities run at the higher rate.

## 6. Internal headroom and noise

Internal headroom scales the signal down before the nonlinear stages and back
up afterwards, so hot signals stay cleaner while the same transfer curve is
used. Optional noise is generated from a deterministic xorshift source plus a
50 Hz hum with 2nd/3rd harmonics, low-passed at 7 kHz; the default levels are
around −90 dBFS. Noise generation uses no allocations and no `Random` state in
the audio callback.

## 7. Mixing, latency and metering

* The oversampler is created with **integer latency**, so the reported latency
  is exact.
* The dry path is delayed by that latency in a fixed ring buffer, keeping the
  parallel mix phase-aligned.
* Mix is a straight unity-gain crossfade (`dry * (1 - mix) + wet * mix`).
* Output level is applied after the mix and is smoothed over 20 ms.
* `Metering` computes GR needle motion (5/12/22 ms attack, 120/260/420 ms
  release depending on Ballistics) and peak input/output levels, publishing
  atomics for the editor at 30 Hz.

## 8. Threading and real-time safety

* No allocations, locks, file access, logging or UI calls in `processBlock`.
* Parameters are read from `std::atomic` raw values once per block.
* Engines for 1×/2×/4×/8× are prepared in `prepareToPlay`; switching
  oversampling does not allocate on the audio thread.
* All DSP state is per-channel and reset deterministically.
* Denormals are handled by `juce::ScopedNoDenormals` in the host plus
  `snapToZero` in recursive filters. The test suite runs with FTZ enabled, as in
  a real DAW.

## 9. Test coverage

`Tests/DSPTests.cpp` (9,749 assertions) includes:

* curve monotonicity, continuity and bounds over level/PR/knee sweeps;
* silence, −160 dBFS and denormal inputs;
* gain-reduction depth and 40 dB ceiling;
* leveling ratio on a 24 dB input step;
* program-dependent release (short burst vs. sustained);
* attack response across Optical Response settings;
* stereo link (quiet channel follows the loud one at 100 %, stays free at 0 %);
* sidechain HPF suppressing low-frequency triggering;
* exact make-up and input gain;
* THD at Color 0, default and maximum;
* 44.1 / 48 / 88.2 / 96 / 192 / 384 kHz stability;
* rapid automation of every relevant parameter;
* deterministic noise;
* the manual-derived targets (limiting flatness, 50 % release timing);
* throughput (≥ 20× real-time required, 34–78× measured on a shared VM).
