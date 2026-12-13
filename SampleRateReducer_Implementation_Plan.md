# Sample Rate Reducer Implementation Plan

Single-file C++ module (`src/SampleRateReducer.cpp`), scaffold copied from a recent
suite module (plugin.hpp/plugin.cpp/Makefile pattern as Supercolour).
Slug `SampleRateReducer`, display name "Sample Rate Reducer".

## Steps

1. Scaffold: project folder `Sample Rate Reducer/` with `src/`, `res/`,
   `presets/SampleRateReducer/`, Makefile, plugin.json (name "Sample Rate Reducer",
   brand Warrior Audio Labs, GPL-3.0-or-later, one module slug `SampleRateReducer`).
2. Module struct:
   - ParamId order = panel creation order: AMOUNT, BITS, SMOOTH, MIX, OUTPUT_LEVEL.
   - InputId: AUDIO_IN (poly), AMOUNT_CV, MIX_CV, BITS_CV, SMOOTH_CV.
     OutputId: AUDIO_OUT. LightId: none.
   - Custom ParamQuantity subclasses (parseFirstFloat helper as Supercolour):
     AmountQuantity (effective % + hold samples + Hz/kHz at current engine rate),
     BitsQuantity (int bits/(off), effective incl. CV), SmoothQuantity (%),
     MixQuantity (%), OutputQuantity (% + dB, −inf at 0).
   - Defaults: Amount 0, Bits 16 (snap), Smooth 0, Mix 1, Output 1.
   - Helpers: sanitize, clamp01/clampf/clampi, connected, polyCh, cvVolts(port,ch)
     with channel-0 fallback (Swift rule: ch<n ? ch : 0).
   - Effective-value functions per knob incl. CV (Amount /10, Bits +volts rounded,
     Smooth /10, Mix /10). holdSamples(a) = (int)(1+a*64) Swift formula.
3. DSP per channel, state[16]: holdValue, countdown, avgSum, avgCount, smoothY.
   - Mode 0 sample-and-hold (menu holdMode, default 0): grab when countdown<=0,
     countdown = P−1 (period exactly P; P=1 passthrough — documented deviation).
   - Mode 1 average hold: sum/count over P samples, held average output.
   - Then bits quantise → smooth one-pole `c = 1 − s²·0.99` → mix with dry →
     ×Output×5, clamp ±10. Output channels = input channels.
   - onReset clears all per-channel state.
4. Widget: 60×128.5 mm panel (177×379 px). Rows: y44 Amount x44 / Bits x133;
   y92 Smooth x44 / Mix x133; y140 Output x44. Jacks y196 Audio In x44,
   Amount CV x89, Mix CV x133; y244 Bits CV x44, Smooth CV x89; Audio Out y292 x89.
   Creation order params → inputs → output, monotonic. Screws at box corners.
   RoundBlackSnapKnob for Bits, RoundBlackKnob otherwise, PJ301MPort jacks.
5. Context menu: `Hold mode` submenu with checkmarks (persisted "holdMode" 0..1).
6. SVG generated from final coordinates: dark panel, "Sample Rate Reducer" title
   (or two-line), short label above every control matching spoken names.
7. Presets (JSON params order = ParamId order): Init, Mild Lo-Fi, Telephone,
   Destroyed, Averaged Wash (holdMode=1 in data).
8. Build clean, panel audit script, Rack Scanner source mode (expect no findings
   on new controls). Standalone DSP spot-checks: P at amounts 0/.5/1 → 1/33/65;
   period counting in both modes; bits levels; smooth bypass at 0; Amount readout
   text at 48 kHz (e.g. 50% → 33 samples ≈ 1.45 kHz).
9. Package plain-named `SampleRateReducer-mac-arm64.vcvplugin` to
   `Desktop/test builds/mac/vcv rack plugins/Sample Rate Reducer/`, clean-install,
   hash-verify dylib dist==installed.
10. Completion sweeps, MemoryWrites (project + suite), plain-English report.
    Owner ear tests pending per Acceptance Checklist.

## Risks

- AmountQuantity reads engine sample rate: guard APP null (fallback 48000) as elsewhere.
- Average-mode window must reset sum/count on mode switch side effects — switching
  menu mode mid-stream just changes interpretation next sample; state stays bounded.
- Poly channel count changes mid-run: only ever index state[0..15] with ch<16 guard.
