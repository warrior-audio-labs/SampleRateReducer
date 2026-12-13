# Sample Rate Reducer MemoryWrites

- DESIGN 2026-12-13: Standalone VCV port of the Swift Sample Rate Reducer module from
  the music software session (SampleRateReducer.swift + processSampleRateReducer).
  Verified not already ported: Tri Voice Drums VCV contains TvdSampleRateHold internally
  only; no standalone module installed. Owner decisions: separate package, name
  "Sample Rate Reducer" (slug SampleRateReducer), polyphonic audio in/out, enhanced
  beyond Swift (smoothing/deglitch, bit-depth crush, hold-mode menu sample-and-hold/
  average) with real-unit effective-value speech incl. hold samples + Hz readout.
  Documented deviation: port period = holdSamples (Amount 0 = true passthrough) vs
  Swift counter period hold+1. Docs: SampleRateReducer_Design_Spec.md,
  SampleRateReducer_Implementation_Plan.md, SampleRateReducer_Acceptance_Checklist.md.
  Awaiting owner go-ahead to build.
- BUILD COMPLETE 2026-12-13 (owner go-ahead, built by subagent, centrally verified/installed): single-file src/SampleRateReducer.cpp per spec. Poly audio in/out (unpatched = 1 silent channel), per-channel state/CV ch0 fallback. DSP: period P=(int)(1+a*64), sample-and-hold period exactly P (Amount 0 = passthrough, documented deviation from Swift hold+1 counter) or average-hold window, then Bits 2-16 quantise, Smooth one-pole c=1-s^2*0.99, Mix, Output. Hold mode menu persisted "holdMode"; sweep refinement resets countdown/window state on mode switch. Amount speaks effective % + hold samples + Hz/kHz at engine rate; Bits/Output % + dB. Panel 60x128.5mm, audit clean (11 widgets, min centre 44px, monotonic), Rack Scanner 0 findings, DSP simulation verified (periods 1/33/65, S&H grabs, average windows). 5 presets. Packaged plain-named to test builds/vcv rack plugins/Sample Rate Reducer, clean-installed HASH-OK SHA-256 acb372b4a623f81cb47081d3b03ea8e7b58decae011caa9f2e5b170ca0547768. RESTART RACK. Owner ear tests pending per checklist (Amount 0 passthrough, average vs S&H character, smooth curve).
