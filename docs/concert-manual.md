# Scene and concert manual

Procedure for setting up and running the system live: microphones, gains, bracelets, network. The whole chain (Unity to Wi-Fi to bracelet) has been run in the editor with the sources *Envelope*, *Harmony* and *Env + beat*, and the authors were happy with all three. What is **not** yet verified: a live multi-microphone setup, the choir itself (the harmony source was only tried on the Dagstuhl recordings) and a measured latency. Treat the live parts below as the plan, and correct them after the first rehearsal.

Short version, for the day:

1. Power the bracelets, check they join the Wi-Fi (section "Bracelets and network").
2. Open the scene, check the input device and the number of voices.
3. Sound check: hardware gains, then in-app gains, then silence check.
4. Pick the haptic source, test on one wearer, then start.

## Purpose of the gain settings

The haptic features are computed from the **sum of the four voices**, so the level of each microphone determines how strongly that singer contributes. A channel that is too loud dominates the level and spectrum of the sum. The per-channel pitch (YIN) also requires a suitable level on each channel. The channels must therefore be level-matched before the performance.

Two gain stages are involved:

| Stage | Where | Purpose | Cannot be replaced by |
|-------|-------|---------|-----------------------|
| Hardware gain | Preamp / audio interface | Sets the input headroom: loud enough to be well above noise, low enough not to clip. | The in-app gain: once the input has clipped, the signal is distorted and software cannot restore it. |
| In-app gain (`-`/`+`) | `ChoirHost` | Matches the levels of the four channels to each other, so each singer contributes equally. | The hardware gain: it adjusts only after the input, so it cannot fix clipping or poor signal-to-noise. |

If the hardware gains already bring the singers to similar levels, only small in-app corrections are needed.

## Configuration

1. Open the Unity scene (`Choir` with **ChoirHost**, input object with the input component). Confirm that *Voice Count* matches the number of singers.
2. Project Settings > Audio > DSP Buffer Size = *Best latency*.
3. Select the input device (see [mic-input.md](mic-input.md) for the open questions).

## Sound check (about 5 minutes)

1. Start the scene. The panel at the top left shows one row per voice: note, pitch, level bar, peak value and gain.
2. **Hardware gain.** Each singer sings, one at a time, at the loudest level expected in the performance. Adjust the preamp/interface gain until the peak value reads about 0.5-0.8. If `CLIP` appears (red bar), reduce the hardware gain.
3. **In-app gain.** All singers sing together at performance volume. Use `-` and `+` (1 dB per press) on each voice row until the level bars are about equal for normal singing, with the loudest passages below `CLIP`. **Save gains** stores the values on that computer (PlayerPrefs). **Reset gains** returns all channels to 0 dB.
4. **Silence check.** With all singers quiet, the level bars and the mix level should be near zero. A channel that shows a level in silence is picking up the room or neighbouring singers: reposition the microphone or lower its hardware gain.

## Bracelets and network

Details of the link are in [esp-wifi.md](esp-wifi.md). On the day:

1. **Network.** The computer and every bracelet must be on the same Wi-Fi network. Ideally use a network under the team's control (own router or phone hotspot), not a public or venue network that isolates clients. The bracelet firmware has the network name and password as constants in `tools/beetle_wifi_beating.ino`, so the network must match what was flashed, or the bracelets must be re-flashed, and the computer should open a hotspot.
2. **Power.** Power each bracelet. The bracelet is not battery-integrated yet (the drivers need a separate 5 V supply, see the hardware chapter of the report), so check that supply too.
3. **IP addresses.** Each bracelet prints its IP on the serial monitor (`IP:`, then `(receiving)` once packets arrive). IPs can change between networks or after a restart: enter them in `ChoirHapticAdvancedBridge` (*Esp32 IP* and *Additional Targets*) and re-enable the component or press Play.
4. **Check the link.** Sing or play audio and look at the line under the source buttons (Game view, bottom left): it shows the number of targets and the value being sent. Each wearer should feel the bracelet respond. If one does not, see the checklist at the end of [esp-wifi.md](esp-wifi.md).
5. **Every wearer gets the same signal**, and the four actuators of one bracelet also get the same intensity. There is nothing to configure per person.

## Choosing the haptic source

Switch while playing with the buttons at the bottom left of the Game view.

| Source | What the wearer feels | Use it when |
|--------|-----------------------|-------------|
| *Envelope* (default) | Loudness, with extra punch on onsets | Always a safe choice: it works for any music and needs no key. Use it if unsure. |
| *Env + beat* | The envelope, with a beating added when the harmony is tense | Tonal choir music. Silent when the envelope is silent, never louder than the plain envelope. |
| *Harmony* | Harmonic tension only, while someone sings | Tonal (classical) music and a stable pitch tracking. It needs *Estimate Key* on `ChoirHost` and about 5-10 s of singing before the key settles. |

Key and tension are only meaningful for Western tonal music. Both harmony sources were tested on the Dagstuhl ChoirSet recordings, **not** on our own choir yet, so listen to the first piece before relying on them and fall back to *Envelope* if the vibration feels random.

## During the performance

- Gains are not changed while singing; adjust only between pieces. A gain change is an immediate step in the signal: it shifts the level and spectrum of the sum abruptly and can trigger a false onset, which the audience would feel as a jolt.
- Monitor each channel for `CLIP`. Also monitor the pitch field of each voice row (see below): `--` while that singer is singing indicates a level that is too low, or excessive noise.
- If a microphone fails or is very noisy, press `-` on that channel until it reads about -40 dB. It then no longer affects the sum.
- If Unity stops or the link drops, the bracelet firmware switches the vibration off after about 300 ms. If a bracelet keeps vibrating, power-cycle it.
- If the key readout flips or the vibration in a harmony source looks arbitrary, switch to *Envelope*. This costs nothing and is always safe.

## Reading the voice rows

Each row of the panel at the top left has the form `V1 C4  261.6 Hz`: voice number, note name, pitch in Hz. When no pitch is detected, the note shows `--` and the pitch reads `0.0 Hz` (for example `V2 --    0.0 Hz`). This is the normal state when a singer is silent, and the unusual one only when that singer is singing. The `YIN` checkbox at the start of a row switches pitch tracking for that source on or off; with it off the row always reads `--`, but the level meter and the gain still work.

## After the performance

- The gains remain saved on the machine. Record the final values and the interface settings in the rehearsal log so that the setup can be reproduced.
- Note which haptic source was used, the bracelet IPs and anything the wearers said about delay or intensity. Latency has only been judged by impression so far; a measured value would be the most useful addition.
