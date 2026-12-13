# Sample Rate Reducer Acceptance Checklist (owner ear tests, VoiceOver + Rack)

Restart Rack after install. All tests with the module fresh from the browser unless noted.

## Default character

- [ ] Init preset / defaults (Amount 0%): output is clean passthrough, identical to dry.
      (Documented deviation from Swift, whose counter still held 2 samples at Amount 0.)
- [ ] Amount rising makes the signal progressively grainier/lo-fi at the spoken hold rate.
- [ ] Mix 0% is exact dry passthrough at any Amount. Output Level 0% is silent.

## Enhancements

- [ ] Average hold mode sounds smoother/darker than sample-and-hold at equal Amount,
      with less aliasing bite; persists after saving/reloading the patch.
- [ ] Bits 16 is no-change (off); 8 bits gritty; 4 bits coarse; 2 bits extreme steps.
- [ ] Smooth at 0% leaves staircase clicks raw; rising Smooth softens them toward a
      filtered lo-fi wash without simply turning the module into a lowpass at Mix 0%.

## CV behaviour (effective values must be spoken as CV moves)

- [ ] Amount CV sweeps the crunch live; the Amount knob speaks effective % + hold + rate.
- [ ] Mix/Bits/Smooth CVs sweep their effects audibly (Smooth CV live deglitching).
- [ ] Polyphonic audio in processes each channel with independent hold state;
      a mono CV cable affects all channels.

## Spoken values

- [ ] Amount speaks e.g. "50%, hold 33 samples (1.45 kHz)" and updates with CV and
      with the Rack sample rate.
- [ ] Bits speaks integer bits, "16 bits (off)" at maximum. Output speaks % and dB.
- [ ] Tab order follows the panel rows; every control has a clear specific name.
