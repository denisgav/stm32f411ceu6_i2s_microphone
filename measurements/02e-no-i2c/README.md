# Run 02e · ICS-43434 with I²C disconnected

The 130 Hz tone and its harmonics fell to the surrounding background on both channels. The pattern closely resembles the fully disconnected run. A separate 50 Hz peak remains.

[Original recording](silence_no_i2c_ics43434.wav) · [Four-run comparison](comparison.csv) · [Channel measurements](channels.csv) · [Spectrum](spectrum.csv)

| Condition | 130 Hz | 260 Hz | 390 Hz | 520 Hz | 20 Hz–20 kHz |
|---|---:|---:|---:|---:|---:|
| [02b · Baseline](../02b-breadboard-silence/README.md) | −76.2 | −85.5 | −86.9 | −78.3 | −71.0 |
| [02c · OLED disconnected](../02c-no-lcd/README.md) | −103.4 | −108.9 | −108.1 | −112.0 | −71.9 |
| [02d · Updates disabled](../02d-oled-no-updates/README.md) | −74.2 | −81.8 | −84.4 | −77.5 | −69.6 |
| 02e · No I²C | −105.9 | −107.6 | −109.1 | −114.4 | −75.6 |

![Comparison of the four ICS-43434 recordings](spectra.svg)

## What changed

Relative to 02d, the 130 Hz band fell 31.8 dB and the 520 Hz band fell 36.9 dB. All four center bins are within 1.3 dB of their local background in 02e. The 50 Hz band measured −83.4 dBFS. Median broadband background fell 6.0 dB, though room sounds differed between recordings.

The filename and prior test plan suggest VCC and GND remained connected with SDA and SCL removed. Power cycling, panel state, gain and firmware were unconfirmed. In 02d the firmware skipped OLED initialization as well as updates. If the panel retained its previous state in 02d but started uninitialized in 02e, its electrical load could have changed. This comparison alone cannot identify the interference path or predict how much a dedicated microphone LDO will help.

## Next check

Repeat 02d with all four wires connected after a full power cycle, keeping initialization and updates disabled. Record whether the screen is blank. Compare with a cold start using VCC and GND only. If both are quiet, initialize the panel once with a static image and stop redraws. If the fully wired cold start alone restores the tones, test SDA and SCL separately with power off during rewiring. Keep USB power, gain, room and geometry fixed.

## Reproduction

Run `python3 ../02b-breadboard-silence/analyze.py` then `python3 compare.py` here with libfftw3.so.3 available. The 48 kHz stereo 32-bit PCM file provided 32 complete one-second Hann windows. Table values are dBFS, using median band power per channel then averaging channel readings in dB. Tone bands span ±1 Hz. Local background uses the median of bins 3–10 Hz either side of each center.
