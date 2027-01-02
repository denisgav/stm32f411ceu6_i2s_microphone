# Run 02 · Different speaker on the breadboard

The second speaker restored the missing beginnings of the tone and pink noise. It also produced substantially more bass. The SPH0645 offset and elevated harmonics persisted, as did the ICS-43434 background tones.

[Phone baseline](../01-breadboard-phone/README.md) · [Reference](../mic-test-40s.wav) · [Channel results](channels.csv) · [Sweep](sweep.csv) · [Pink noise bands](pink-bands.csv)

Original stereo 48 kHz PCM files are [INMP441](orig_inmp441.wav), [ICS-43434](orig_ics43434.wav) and [SPH0645](orig_sph0645.wav). The SPH0645 right channel is intentionally silent and all its samples are zero. Run 02 uses 32-bit WAVs versus 16-bit in run 01. Levels use full-scale normalization and DC values use equivalent signed 16-bit counts. File width alone does not establish capture resolution.

Assumed unchanged from run 01 is the solderless breadboard powered from the Black Pill 3.3 V rail. The dedicated microphone LDO is planned for the PCB. Speaker model, level, geometry, recording gain, firmware revision and processing settings were unconfirmed. Audible movement during quiet sections affects the background measurements.

## Phone → second speaker

| Input | 1 kHz RMS (dBFS) | Quiet (dBFS) | Margin (dB) | Tone THD |
|---|---:|---:|---:|---:|
| INMP441 | −44.3 → −46.5 | −82.4 → −79.9 | 38.1 → 33.5 | 0.17% → 0.28% |
| ICS-43434 | −41.7 → −39.1 | −72.0 → −71.7 | 30.3 → 32.6 | 0.17% → 0.14% |
| SPH0645 | −45.7 → −46.2 | −80.6 → −80.6 | 34.9 → 34.4 | 1.57% → 1.71% |

Stereo results average channel readings before final rounding. Margin compares the steady tone with the median 20 Hz–20 kHz background in eleven one-second quiet windows. THD uses the median ratio of harmonics 2–10 to the fundamental over eight half-second windows. These measurements include playback, room and capture effects. The margins are too close to rank microphone self-noise.

![Comparison of pink noise bands](comparison.svg)

The plot uses seconds 13–21 of the aligned test. Relative to the 1 kHz octave, the 125 Hz band gained about 23 dB on every input. This common change points to playback or room effects. Avoid deriving microphone EQ from it. The sweep CSV uses 100 ms windows from 24.5 to 34 s, integrating ±7% around the nominal frequency for comparison with run 01.

## Findings and next checks

- **Timing and peaks.** The tone measured 999.93–999.97 Hz. With ends aligned, both signals started within about 10 ms of the reference, versus 230–470 ms late before. That makes the previous playback path worth checking first. No active channel reached digital full scale. The highest absolute peak was −21.9 dBFS including DC.
- **SPH0645.** Mean offset changed from −1,840 to −1,844 counts (−5.63% of full scale). Distortion remained above 1.5% at a similar tone level. Capture raw I²S words before gain and check clock edge, bit alignment and signed conversion. Repeat at two playback levels. Removing DC alone cannot remove the measured harmonics.
- **ICS-43434.** Both channels again show peaks at 130 and 520 Hz. The right channel’s 100 ms means ranged from −712 to +694 counts over the aligned test, despite a small overall mean. The right tone was 1.6 dB louder this time, so defer fixed balance correction.
- **INMP441.** Right was 1.3 dB louder, close to the previous 1.4 dB. Mean offset stayed near zero. Use this pair as a comparison input and rotate the array to check whether the imbalance follows position.
- **Power test.** With playback equipment off, record 30 seconds per input at fixed gain. Repeat with the OLED updates disabled and compare 50, 130, 260 and 520 Hz. For the PCB test, repeat on the same board with each supply separately if selectable. A change in board layout can also change pickup. The LDO benefit remains unmeasured.
