# Microphone measurements

Use the same [40-second test signal](mic-test-40s.wav) for every playback run. Keep each run’s original WAVs, setup notes and results together. The folders are numbered in test order.

| Run | Playback | Microphone supply | Status |
|---|---|---|---|
| [01 · Breadboard baseline](01-breadboard-phone/README.md) | Phone speaker | Black Pill 3.3 V rail | Recorded and analyzed |
| [02 · Speaker comparison](02-breadboard-speaker/README.md) | Different speaker | Same Black Pill rail | Recorded and analyzed |
| [02b · Silence](02b-breadboard-silence/README.md) | Room background | Black Pill rail assumed | Recorded and analyzed |
| [02c · Display disconnected](02c-no-lcd/README.md) | Room background | Black Pill rail assumed | Recorded and analyzed |
| [02d · OLED connected, updates disabled](02d-oled-no-updates/README.md) | Room background | Black Pill rail assumed | Recorded and analyzed |
| [02e · ICS-43434 without I²C](02e-no-i2c/README.md) | Room background | Black Pill rail assumed | Recorded and analyzed |
| [02f · ICS-43434 with blank OLED](02f-oled-blank/README.md) | Room background | Black Pill rail assumed | Recorded and analyzed |
| [02g · Timed OLED test](02g-oled-timed/README.md) | Four display states | Black Pill rail assumed | Recorded and analyzed |
| 03 · PCB comparison | Same speaker as run 02 | Dedicated 3.3 V microphone LDO | Planned |

The reference is mono PCM, 48 kHz, 16-bit. Record in stereo to preserve channel differences.

| Reference time | Signal |
|---|---|
| 0–5 s | Quiet |
| 5–10 s | 1 kHz tone |
| 10–12 s | Quiet |
| 12–22 s | Pink noise |
| 22–24 s | Quiet |
| 24–34 s | Log sweep from 200 Hz to 12 kHz |
| 34–40 s | Quiet |

## Separating speaker and power effects

Run 02 used a different speaker and 32-bit PCM. For run 03, keep the speaker, playback level, position, recording gain, format and firmware from run 02. Record 30 seconds of room sound per microphone with playback off on both boards. Compare the 20 Hz–20 kHz background, low-frequency drift, DC offset and narrow peaks at 50, 100, 130 and 520 Hz.

A breadboard-to-PCB comparison includes layout, grounding, wiring and acoustic changes. To isolate the LDO, consider a selectable microphone supply on the PCB. Compare the two supplies on that same PCB, one at a time, with all other conditions fixed. Keep regulator outputs isolated. Repeat each condition to check variability.
