# What to implement, piece by piece

Do one step at a time. Each step is one small script plus a test in `dsp/Haptics.Dsp.Tests`, and leaves the project working. Script names are in [scripts.md](scripts.md).

## 0. Done
- [x] Spectral features (RMS, centroid, spread, skewness, entropy, ZCR, flux, onset), YIN pitch per voice, choir wiring (features on the mix only).
- [x] YIN switchable per source (any source count) + features of the summed mix, `IHarmonyAnalyzer` plug-in point (it only sees sources with YIN on).

## 1. Verify what exists (do first)
- [x] Open `unity/` in Unity, fix compile errors ([unity-setup.md](unity-setup.md)).
- [x] Sing into it (clip, then VB-Cable): pitch and note names were judged good, also on the Dagstuhl quartets.
- [ ] Measure YIN + FFT cost for 4 voices on the audio thread.

## 2. Pitch -> notes
- [x] `PitchClass`: Hz -> MIDI note, pitch class 0..11, cents off (tested). `ChoirHost` still has its own private `NoteName`; switch it over when convenient.
- [x] `PitchClassHistogram` (fast / slow), `TuningTracker` (drift), `HarmonyTracker` (pitch smoothing, hysteresis, per-voice state). Synthetic tests only.

Test material for sections 2-5: Dagstuhl ChoirSet quartets via `MultiClipInput`. Scope: Western tonal (classical) music only, which is also what key estimation and the tension models are validated for.

## 3. Chord recognition
- [ ] `ChordRecognizer`: from the voiced pitch classes, find root + quality (major, minor, dim, aug, sus, 7th). Implement `IHarmonyAnalyzer` and assign it to `Choir.HarmonyAnalyzer`. Start with template matching. Decide: what to output with 2 voices or noisy pitches.

## 4. Key estimation
- [x] `KeyEstimator`: slow histogram correlated with the 24 Temperley key profiles -> tonic + mode + confidence, with switch hysteresis. Shown in the HUD. Synthetic tests only.
- [x] Check the key and tuning readout on the Dagstuhl quartets in the editor.
- [ ] Check it on **our own choir** once we have its recordings or a rehearsal; tune `SwitchSeconds`, histogram time constants and `MinEvidence` if it is slow or flips.

## 5. Harmonic tension
- [x] `HarmonicTension` (model chosen: Tonal Interval Space, Bernardes et al. 2016, no chord labels). In `HarmonyFrame` (`Tension`, `TensionKeyDistance`, `TensionDissonance`). Synthetic tests only.
- [ ] Tune the tension on the Dagstuhl quartets by ear: `KeyWeight`, `DissonanceFloor`, `FullDissonance`, `FullKeyDistance`, and the 0.5 s fast histogram (it delays chord changes by about that much). Decide smoothing before it drives the haptics.
- [x] Key, tuning and tension are shown in the `ChoirHost` display (chord later).

## 6. Later, after tension works
- [x] Haptic mapping: loudness (+ onset punch), tension, and loudness with beating (`ChoirHapticAdvancedBridge`), tried on the bracelet and judged satisfying. Harmony sources only tried on the dataset, not on our choir; to develop further.
- [x] Wi-Fi/UDP sink to the ESP32 bracelets (replaces Bluetooth), several bracelets, safety timeout in the firmware.
- [ ] Real multi-mic input (one multichannel device or several; e.g. Lasp), since `AudioSourceInput` may down-mix. Needed at the festival. Stand-in for demos and testing: `MultiClipInput` (per-singer mono files).
- [ ] Measure the latency (mic to vibration) and the audio-thread CPU load; so far only judged by impression.
- [ ] Standalone build instead of running in the Unity editor.
- [ ] Optional: use the four actuators differently (patterns, directions), and read the bracelet's MPU-6050 for the visuals part (it is only printed on serial now).
