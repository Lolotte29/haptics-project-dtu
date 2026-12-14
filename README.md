# haptics-project-dtu

Real-time musical feature extraction in Unity for a haptics project. Special course project (DTU, fall 2026): *Feeling the Beat*, a wrist bracelet that lets audience members, in particular deaf and hard-of-hearing festival-goers, feel live music as vibration. This repository is the software part: it analyses a 4-singer choir (one microphone each; VB-Cable or recordings for now) and sends one shared haptic signal over Wi-Fi/UDP to ESP32 bracelets with four LRA actuators. The loudness-based mapping and the two harmony-based mappings were all tried on the bracelet; the harmony analysis was only tested on the Dagstuhl ChoirSet recordings, not on our own choir. Agents: read [CLAUDE.md](CLAUDE.md).

## Quick start

1. Install **Git** and **Unity Hub**, then clone this repository.
2. In Unity Hub, add the **`unity/`** folder as a project and open it with **Unity 6000.6.0f1** (Hub offers to install it).
3. Open `Assets/main.unity` and press Play. It uses the computer's default microphone; the analysis shows on screen, top left.

Details (audio input options, VB-Cable, settings): [docs/unity-setup.md](docs/unity-setup.md).

## Layout

| Path | Purpose |
|------|---------|
| `unity/Assets/Scripts/Dsp/` | Unity-free C# analysis code, in `Core/`, `Voice/`, `Choir/` (the part to test and extend). |
| `unity/Assets/Scripts/Unity/` | Unity adapters: `ChoirHost` (pipeline + on-screen display), the inputs (`AudioSourceInput`, `MultiClipInput`), plots and the UDP bridge to the bracelets. |
| `tools/` | ESP32 bracelet firmware (`beetle_wifi_beating.ino`) and a UDP listener to test without a bracelet. |
| `report/` | LaTeX skeleton for the software part of the course report. |
| `dsp/` | Plain .NET project + xUnit tests that compile the DSP files without Unity: `cd dsp && dotnet test Haptics.Dsp.Tests`. |
| `docs/unity-setup.md` | How to open the project in Unity and try it. |
| `docs/scripts.md` | Map of every script, grouped by pipeline stage, with status. |
| `docs/roadmap.md` | What to implement next, in order. |
| `docs/mic-input.md` | Microphone connection options and open questions (for the supervisor). |
| `docs/concert-manual.md` | Sound check: gains, what to watch live. |
| `docs/esp-wifi.md` | Wi-Fi/UDP link to the ESP bracelets: packet format, setup, test without an ESP. |
| `docs/testing-features.md` | What each displayed feature should do when testing. |

## What it computes

- **Per singer** (2+ sources): pitch only (YIN), to feed harmony analysis. Each channel also has a gain trim, a level meter and a peak/clip meter.
- **Summed signal** (`Choir.Mix`): level (RMS), spectral centroid / spread / skewness / entropy / flux, zero-crossing rate, onsets, computed once on the sum of all channels, or on the single source when there is only one. YIN pitch tracking is optional per source (HUD toggle).
- **Harmony** (optional, `Estimate Key`): pitch classes of all voices, key estimate and harmonic tension 0..1. Tested on synthetic signals and the Dagstuhl quartets.
- **Haptic output** (`ChoirHapticAdvancedBridge`): one intensity from loudness and onsets, from harmonic tension, or the loudness with a tension-driven beating; sent over UDP to one or several bracelets.
- **Not done** ([roadmap](docs/roadmap.md)): chord recognition, live multi-microphone input, a measured latency.
