# Run 02b · Breadboard silence

The 130 Hz tone appears on every active channel. It is strongest on both ICS-43434 channels, where the 520 Hz harmonic also stands out. These tones persisted without the test signal. The source could be acoustic or electrical. The recordings do not establish whether the OLED, shared supply or another device is responsible.

[Channel measurements](channels.csv) · [Median spectrum, 2–1000 Hz](spectrum.csv) · [Analysis script](analyze.py) · [Speaker test](../02-breadboard-speaker/README.md)

## Median levels in dBFS

| Capture | 20 Hz–20 kHz | 50 Hz | 130 Hz | 520 Hz | Remaining background |
|---|---:|---:|---:|---:|---:|
| [INMP441](silence_inmp441.wav) | −81.4 | −98.8 | −93.2 | −100.4 | −82.3 |
| [ICS-43434](silence_ics43434.wav) | −71.0 | −86.5 | −76.2 | −78.3 | −74.8 |
| [SPH0645](silence_sph0645.wav) | −79.5 | −85.1 | −84.2 | −92.2 | −85.0 |

Remaining background excludes ±1 Hz around 50, 100, 130, 260, 390 and 520 Hz in the calculation only. The effect is largest on SPH0645 (5.4 dB), then ICS-43434 (3.8 dB) and INMP441 (0.9 dB). This is a diagnostic estimate. No audio was filtered.

- **INMP441** recorded the lowest total background. The previous speaker run measured −79.9 dBFS during quiet passages. Occasional movement is audible here too.
- **ICS-43434** remains about 10 dB above INMP441 in total background. Slow right-channel movement also repeats, with 100 ms averages spanning −690 to +690 equivalent 16-bit counts. The 20 Hz lower measurement limit excludes most of that drift.
- **SPH0645** has a steady mean of −1,840 equivalent counts (−5.62% of full scale), close to −1,840 and −1,844 in the earlier runs. This offset is separate from the audible hum. The right channel is intentionally all zero.

## Next controlled test

Keep the board and microphone positions, recording gain, USB connection and room unchanged. Record the ICS-43434 for 30 seconds with the OLED connected, then power down and disconnect the OLED module completely. Repeat the recording and restore the original setup for a third take. Verify that USB capture still runs. Pausing redraws alone leaves the display powered. Compare 130 and 520 Hz in all three takes. A repeatable drop with the display disconnected would implicate the display or its electrical load. If unchanged, test nearby equipment and USB power separately. Compare the dedicated LDO later with the same PCB and geometry if possible.

## Method

Assumed the same Black Pill 3.3 V supply. OLED state, speaker power, gain and firmware were unconfirmed. These are room and system measurements, with no calibrated self-noise inference. Files are stereo 48 kHz signed 32-bit PCM. Run `python3 analyze.py` here with Python 3 and libfftw3.so.3 to regenerate both CSVs.

Each complete second (32 for ICS and INMP, 31 for SPH) uses a Hann window with power correction and 1 Hz FFT bins. Sum bin powers per band before taking the median over time. The table averages active channel readings in dB. Spectrum CSV values are per bin. DC uses the full file, scaled to signed 16-bit equivalents for comparison.
