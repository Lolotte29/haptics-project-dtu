# Unity setup

`unity/` is a complete Unity project (Unity **6000.6.0f1**, URP): settings, packages, scene and `.meta` files are all committed. Nothing to generate.

## 0. Requirements

- **Git** (to clone the repository).
- **Unity Hub** and **Unity 6000.6.0f1**. The exact version is in `unity/ProjectSettings/ProjectVersion.txt`; Unity Hub offers to install it when the project is opened. Use that version, otherwise Unity may upgrade the project files.
- A **microphone** (the built-in laptop mic or a headset is fine) or an audio file with singing.

## 1. Clone and open

```bash
git clone https://github.com/Lolotte29/haptics-project-dtu
cd haptics-project-dtu
```

Unity Hub > **Add > Add project from disk**, pick the **`unity/`** folder (not the repository root), and open it with Unity 6000.6.0f1. The first import takes a few minutes.

Then set **Edit > Project Settings > Audio > DSP Buffer Size = Best latency**. The committed value is currently the default (1024), which adds delay; "Best latency" is better for live use.

## 2. Scene

Open `Assets/main.unity`. It already has `Choir` (**ChoirHost**, Voice Count 4; the *Pitch Enabled* list switches YIN on or off per source, also in the HUD) and `Input` (**AudioSource** + **AudioSourceInput**, Host assigned, *Use Microphone* ticked). Nothing to wire.

The project compiles and runs. If the Console shows compile errors anyway, check that the `unity/` folder was opened with the right Unity version.

## 3. Try it

There are three ways to feed audio in. Pick one:

**Microphone (the simplest, recommended to start):** on `AudioSourceInput` keep *Use Microphone* ticked and leave *Microphone Device* empty, which uses the computer's default microphone. Press Play and sing or talk. The top-left display shows each voice's pitch, note, level, peak and gain trim (with save / reset buttons). A normal mic is one channel, so only voice 1 shows signal; the other voices show `--`. The names of all detected devices are printed to the Console at start, to pick another one (paste its name into *Microphone Device*). Allow microphone access if Windows asks.

**Audio clip (no microphone):** untick *Use Microphone*, assign a singing clip to the AudioSource (Loop + Play On Awake) and press Play.

**VB-Cable (used by the developer):** [VB-Audio Virtual Cable](https://vb-audio.com/Cable/) is a free program that creates a "virtual audio cable": sound played by another program (for example a recording or a DAW) comes out as if it were a microphone. It is handy for testing with a fixed recording and reproducible input. After installing it, tick *Use Microphone* and paste the cable's device name (typically `CABLE Output (VB-Audio Virtual Cable)`) into *Microphone Device*. A stereo cable gives voices 1 and 2 only. It is not needed with a real microphone.

See [testing-features.md](testing-features.md) for what to expect from each feature and [concert-manual.md](concert-manual.md) for the sound check.

## Send to the bracelets (optional)

`ChoirHapticAdvancedBridge` (on the `Choir` object) sends the haptic value over UDP. Put each bracelet's IP in *Esp32 IP* / *Additional Targets*, pick the source with the buttons at the bottom left of the Game view (*Envelope*, *Harmony*, *Env + beat*) and see [esp-wifi.md](esp-wifi.md) for the network and a test without hardware. Procedure for a live session: [concert-manual.md](concert-manual.md).

## 4. What to check and report back

- Console errors or compile errors.
- Does a sung note show a stable, correct pitch and note name?
- Do the voice rows update smoothly, with `--` for channels that carry no signal?
- Do the gain `-`/`+` and *Save gains* buttons work, and are the values still there after stopping and restarting Play?
- Does the display show the right mode and a sensible mix level/centroid (Voice Count 1 vs 4)?
- Audio-thread CPU in the Profiler (Window > Analysis > Profiler).

When adding scripts or scenes in Unity, commit them together with their `.meta` files. `Library/`, `Temp/`, `Logs/`, `UserSettings/` are git-ignored.

## Separate recordings per singer (e.g. Dagstuhl ChoirSet)

1. Import the 4 mono WAVs (one per singer, same sample rate) into `Assets/`. In each clip's import settings set **Load Type = Decompress On Load**.
2. On the `Input` object (or a new one) add **MultiClipInput**, assign *Host* (ChoirHost) and drag the 4 clips into *Clips* in voice order. Use the same microphone type for every singer (e.g. the dynamic or headset track, not the larynx one).
3. Disable the *AudioSourceInput* component so only one input feeds the host. Press Play: the quartet is audible (*Monitor*), and the HUD shows per-voice pitch, level and gains.

## HUD and plots
- The ChoirHost HUD (top left) and the plots (to its right) use a dark panel style (`HudStyle`) and a dark camera background, so the text stays readable. The plots shrink to fit the free space and never go under the HUD.
- In the Game view press **H** to hide or show the HUD and **G** to hide or show the plots.
- Per-voice pitch range: *Pitch Min Hz* / *Pitch Max Hz* on the ChoirHost (a bass voice needs about 60-65 Hz as its minimum). Changes apply on Play.

