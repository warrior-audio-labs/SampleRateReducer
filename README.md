# Sample Rate Reducer

<!-- OWNER DESCRIPTION TEXT GOES HERE: the module owner will type/paste the
     description of what this module is. The agent replaces this comment block
     with that verbatim text. Everything below is written by the agent. -->

_Placeholder — module description to be supplied by the owner._

A polyphonic sample-rate reduction effect for VCV Rack, designed for
RackAccess and VoiceOver: every control is a standard Rack widget with a clear
spoken name, and every knob speaks real-world effective values, including CV
modulation.

## Using Sample Rate Reducer with VoiceOver and RackAccess

Tab order follows the panel, top to bottom:

1. **Amount** — how far the sample rate is reduced. Spoken as percent plus the
   resulting hold length and rate — for example “50%, hold 33 samples
   (1.45 kHz)”. Amount 0% holds 1 sample: exact passthrough. With Amount CV
   patched, the spoken value is the effective combined value while CV moves.
2. **Bits** — bit-depth quantisation of the reduced signal, 2 to 16 bits.
   Spoken as “8 bits”, or “16 bits (off)” at maximum. Bits CV adds or subtracts
   bits (1 volt = 1 bit).
3. **Smooth** — one-pole smoothing after the hold, softening staircase clicks
   toward a filtered lo-fi wash. Spoken as effective percent including Smooth
   CV; 0% is exact bypass.
4. **Mix** — dry/wet mix. Spoken as effective percent including Mix CV.
5. **Output Level** — spoken as percent and decibels.

Then the ports, in panel order: **Audio Input** (polyphonic, up to 16 channels),
**Amount CV Input**, **Mix CV Input**, **Bits CV Input**, **Smooth CV Input**,
and **Audio Output** (polyphonic; channel count follows the audio input).

CV behaviour: each CV input can be mono (one cable drives every audio channel)
or polyphonic (per-channel values, with channel 1 used for channels beyond the
CV cable’s count). Amount, Mix, and Smooth CVs sum at ±5 V = ±50% of range;
Bits CV is 1 volt per bit.

The **Hold mode** is chosen from the module’s context menu (right-click the
module, or use the RackAccess context menu key): **Hold mode → Sample and hold**
(default) or **Average hold**. Sample and hold repeats each grabbed sample for
the hold period; Average hold outputs the average of each period, held until the
next period completes — smoother and darker at the same Amount. The current mode
is shown in the menu and persists in saved patches.

Five factory presets are included: Init, Mild Lo-Fi, Telephone, Destroyed, and
Averaged Wash.

## Controls reference

| Control | Range | Default | Spoken value |
|---|---|---|---|
| Amount | 0–100% | 0% | percent, hold length in samples, and rate (Hz/kHz), effective with CV |
| Bits | 2–16 bits | 16 bits (off) | integer bits, effective with CV |
| Smooth | 0–100% | 0% | percent, effective with CV (0% = bypass) |
| Mix | 0–100% | 100% | percent, effective with CV |
| Output Level | 0–100% | 100% | percent and dB |

Hold length is 1 + Amount×64 samples (1 to 65), so the audible rate is the
Rack sample rate divided by the hold length — the Amount readout speaks both.

## Ports

| Port | Type | Notes |
|---|---|---|
| Audio Input | polyphonic audio in | up to 16 channels, nominal ±5 V |
| Amount CV Input | CV in | ±5 V adds ±50% amount |
| Mix CV Input | CV in | ±5 V adds ±50% mix |
| Bits CV Input | CV in | 1 volt = 1 bit |
| Smooth CV Input | CV in | ±5 V adds ±50% smoothing |
| Audio Output | polyphonic audio out | channel count follows Audio Input |

## Building from source

Requirements: [VCV Rack](https://vcvrack.com/) 2.x and the
[Rack SDK](https://vcvrack.com/downloads/) for your platform, plus GNU Make and a
C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/SampleRateReducer-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `v2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json`).

## Installation

Manual install: unzip the `.vcvplugin` package into Rack’s user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence and origins

Sample Rate Reducer is free software under the **GNU General Public License
v3.0 or later** (see the `LICENSE` file). It is an original C++ implementation,
ported from the author’s own Swift `Sample Rate Reducer` module (same 1–65
sample hold character; this port’s period is exactly the spoken hold length, so
Amount 0% is true passthrough). No third-party code or content is included.
