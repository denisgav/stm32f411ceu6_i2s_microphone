# Run 02f · ICS-43434 with blank OLED

The 130 Hz tone and its harmonics stayed at the local background level. Assuming all four OLED wires were reconnected after a full power cycle, the wiring alone did not reproduce the interference. The OLED's operating state is the next variable to isolate.

[Recording](silence_lcd_blank_ics43434.wav) · [Channel results](channels.csv) · [Five-run comparison](comparison.csv) · [Spectrum](spectrum.csv)

| Condition | 130 Hz | 260 Hz | 390 Hz | 520 Hz |
|---|---:|---:|---:|---:|
| [02b · Baseline](../02b-breadboard-silence/README.md) | −76.2 | −85.5 | −86.9 | −78.3 |
| [02c · OLED disconnected](../02c-no-lcd/README.md) | −103.4 | −108.9 | −108.1 | −112.0 |
| [02d · Updates disabled, panel state unknown](../02d-oled-no-updates/README.md) | −74.2 | −81.8 | −84.4 | −77.5 |
| [02e · No I²C](../02e-no-i2c/README.md) | −105.9 | −107.6 | −109.1 | −114.4 |
| 02f · Blank OLED | −104.9 | −108.0 | −107.5 | −114.6 |

![Five ICS-43434 spectra](spectra.svg)

## Interpretation

The 130 and 520 Hz bands fell 30.7 and 37.0 dB from 02d. All four center bins were within 1.5 dB of their local background. The current lcd.c skips initialization and drawing. A blank screen does not establish the controller's internal state. Wiring, cold start and unchanged gain are inferred from the test plan. The data cannot yet distinguish supply, ground, acoustic or radiated coupling.

Room voices are audible. The 20 Hz–20 kHz median was −75.84 dBFS left and −71.95 right. Recalculating over 80 Hz–20 kHz gave −78.98 and −78.93 dBFS. The right channel's excess energy was concentrated at low frequencies. The 2–19 Hz band also showed substantial movement, especially on the right. These figures describe the recording environment and capture chain.

## Next test

Keep all wiring and gain fixed. From a cold start record a blank interval, initialize once and draw a fixed visible image, then stop redraws. Finally switch the panel off by command. Allow 30 seconds per state and exclude transitions. If the tones follow the static lit interval, ongoing I²C transfers are unnecessary. If they stay absent, repeat with normal updates enabled.

## Reproduction

Run `python3 ../02b-breadboard-silence/analyze.py` then `python3 compare.py` here with libfftw3.so.3. The 48 kHz stereo 32-bit recording yielded 32 complete one-second Hann windows. Table values are dBFS, using median power within ±1 Hz then averaging the two readings in dB. Local background uses the median of bins 3–10 Hz on each side. The extra 80 Hz check sums bins 80 through 20000 per window before taking the median.
