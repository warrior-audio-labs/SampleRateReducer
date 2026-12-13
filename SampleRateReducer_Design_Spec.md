# Sample Rate Reducer Design Spec (Warrior Audio Labs)

Status: designed 2026-12-13, awaiting owner go-ahead to build.
Provisional name: **Sample Rate Reducer** (owner choice, Swift name kept). Slug `SampleRateReducer`.
Separate plugin/module package (owner choice). Companion port: Distortion.

## Source of truth

Swift module in the music software session (read-only reference, not modified):
- `/Users/studiomac/Documents/open code projects/music software modular/Sources/MusicSoftwareModularCore/SampleRateReducer.swift`
  - `SampleRateReducerDSP.holdSamples`: `Int(1 + a*64)` → 1..65 samples for amount 0..1.
  - Module: Amount (default 0), Mix (1.0), Output Level (1.0); Audio In, Amount CV In, Mix CV In, Audio Out.
  - Per-channel state (`holdValue`, `counter`) in `SampleRateReducerState`.
- Processing: `AudioProcessor+Modules.swift` `processSampleRateReducer` — polyphonic per channel;
  effective amount/mix = clamp01(knob + CV/10); Swift counter grabs a new sample when
  `counter <= 0` then sets `counter = hold`, else decrements — i.e. grab period is hold+1 samples.

The same DSP already lives inside the VCV Tri Voice Drums module (`TvdSampleRateHold`)
as an internal voice effect. This project ports the **standalone** module; it does not
exist as a standalone VCV module yet (verified 2026-12-13).

## Owner decisions (2026-12-13)

- Separate package per module, Swift names kept.
- Polyphonic audio in/out (up to 16 channels), per-channel state, per-channel CV with
  channel-0 fallback when a CV cable has fewer channels (Swift behaviour).
- Enhanced beyond Swift (owner selected): smoothing/deglitch, bit-depth crush,
  hold-mode choice. Real-unit spoken displays (effective values incl. CV, hold + Hz readout).

## Deliberate deviation from Swift (documented)

The Swift counter makes the grab period hold+1 samples, so Amount 0 still holds every
2nd sample — the knob does not reach true passthrough. The port defines period =
holdSamples (1..65), so Amount 0 is sample-accurate passthrough and the spoken hold
length is truthful. At higher amounts the audible difference is negligible. Owner ear
test point: confirm Amount 0 clean passthrough is preferred.

## Signal chain (per channel, normalised domain x = volts/5, sanitised)

1. Amount: `a = clamp01(Amount% + AmountCV/10)`; period `P = (int)(1 + a*64)` (Swift formula).
2. Hold mode (context menu, persisted, default sample-and-hold):
   - 0 Sample and hold: grab x, output it unchanged for P samples (P=1 is passthrough).
   - 1 Average hold: accumulate x over each P-sample window, output the window average
     held until the next window completes.
   Per-channel state: hold value, countdown, window sum/count.
3. Bits: `b = clamp(round(Bits + BitsCV), 2, 16)` (1 V = 1 bit). Below 16, quantise
   `y = round(y·2^(b−1)) / 2^(b−1)`. Default 16 = off.
4. Smooth: `s = clamp01(Smooth% + SmoothCV/10)`; one-pole coeff `c = 1 − s²·0.99`
   (s=0 → 1 exact bypass, default 0; s=1 → 0.01 heavy deglitch). `y += c·(wet − y)`.
5. Mix: `m = clamp01(Mix% + MixCV/10)`; `mixed = x·(1−m) + y·m`.
6. Output: `volts = clamp(mixed · Output · 5, −10, 10)`. Output knob 0..1, default 1.

## Controls

Params (panel order = creation order, top-to-bottom):
1. `Amount` 0..1 default 0 — custom quantity speaks effective % plus hold length and
   rate, e.g. "35%, hold 23 samples (2.09 kHz)" using the current engine sample rate.
2. `Bits` 2..16 default 16, snapped — speaks "N bits" / "16 bits (off)", effective with CV.
3. `Smooth` 0..1 default 0 — speaks effective %.
4. `Mix` 0..1 default 1 — speaks effective %.
5. `Output Level` 0..1 default 1 — speaks % and dB.

Inputs: `Audio Input` (poly), `Amount CV Input`, `Mix CV Input`, `Bits CV Input`,
`Smooth CV Input`. Output: `Audio Output` (poly, channel count follows input).

Context menu: `Hold mode` submenu (Sample and hold / Average hold, checkmarks,
persisted in module JSON).

## Panel

60 mm wide × 128.5 mm (177 × 379 px), SVG generated from final coordinates with a
label above every control (Supercolour pattern). Knob rows y=44 (Amount x=44, Bits x=133),
y=92 (Smooth x=44, Mix x=133), y=140 (Output x=44). Jack rows y=196
(Audio In, Amount CV, Mix CV), y=244 (Bits CV, Smooth CV), Audio Out y=292 x=89.
Columns x=44/89/133 where present. Minimum centre distances ≥45 px — no overlaps.
Widget creation order strictly top-to-bottom, left-to-right in each row.

## Factory presets (params only; hold mode differs where noted)

- Init — Swift defaults (Amount 0%, Mix 100%, Output 100%, Bits 16, Smooth 0%, sample-and-hold).
- Mild Lo-Fi — Amount 35%, Bits 12.
- Telephone — Amount 65%, Bits 8, Smooth 40%.
- Destroyed — Amount 95%, Bits 3, Smooth 15%, Mix 85%.
- Averaged Wash — Amount 50%, Average hold, Bits 10, Smooth 60%.

## Accessibility / RackAccess requirements

- Standard VCV widgets/params/ports/menus only; clear specific spoken names (`... CV Input`).
- Custom ParamQuantity displays speak effective values including CV while CV moves them;
  Amount readout always truthful (period = holdSamples by design).
- Hold mode in a named context submenu with checkmarks — no hidden gestures.
- Contiguous groups: amount/bits, smooth/mix, output; CV jacks grouped under params.
- Sanitise every input; clamp every effective value; state resets cleanly in onReset.

## Open items for ear testing (owner)

- Amount 0 passthrough deviation from Swift (see above).
- Average-hold brightness/loudness vs sample-and-hold at equal settings.
- Smooth coefficient curve (1 − s²·0.99) feel.
