# Run 02c · Silence with the SSD1306 disconnected

The 130 Hz tone and its harmonics dropped on every active input. The strongest change was at 520 Hz on the ICS-43434. This implicates the display setup. The comparison cannot distinguish shared power, ground coupling, radiated pickup or acoustic vibration.

[Previous silence test](../02b-breadboard-silence/README.md) · [Comparison CSV](comparison.csv) · [Channel results](channels.csv) · [Spectrum CSV](spectrum.csv)

| Input | 130 Hz drop | 260 Hz drop | 390 Hz drop | 520 Hz drop | Overall background, previous → disconnected (dBFS) |
|---|---:|---:|---:|---:|---:|
| [ICS-43434](silence_no_lcd_ics43434.wav) | 27.3 dB | 23.3 dB | 21.2 dB | 33.7 dB | −71.0 → −71.9 |
| [INMP441](silence_no_lcd_inmp441.wav) | 20.9 dB | 14.8 dB | 8.4 dB | 16.2 dB | −81.4 → −81.0 |
| [SPH0645](silence_no_lcd_sph0645.wav) | 27.4 dB | 18.4 dB | 16.9 dB | 22.0 dB | −79.5 → −79.0 |

![Previous and disconnected spectra](spectra.svg)

## What remains

- The median 20 Hz–20 kHz background changed by less than 1 dB per input. Movement is audible in the recordings. The quietest one-second levels on ICS-43434 averaged 4.4 dB lower with the OLED disconnected.
- 50 Hz rose by 5.4 dB on ICS-43434 and 5.9 dB on INMP441. The latter change was mostly on the right channel, which rose from −97.7 to −86.5 dBFS. These recordings do not identify the source.
- SPH0645 still has a DC offset of −1,853 equivalent 16-bit counts (−5.65% of full scale). Its unused right channel is all zero. The ICS-43434 right channel still shows slow drift, with 100 ms means from −608 to +741 counts.

## Next test before PCB layout

Reconnect the display and repeat ICS-43434 first, holding USB power, gain, mic position and room conditions fixed. If the 130 and 520 Hz tones return, compare normal updates against a powered display showing the same static image with redraws paused. Then test the dedicated microphone LDO with the OLED active. Keep the display off the microphone rail. Measure the benefit before deciding on digital filtering.

## Reproduction

The filenames indicate no display. Run 02b is assumed to have the display connected, with the same Black Pill supply and capture gain in both runs. These settings were not independently logged. Each run has one recording per input. Stereo 48 kHz 32-bit PCM yielded 31, 32 and 30 complete seconds respectively in table order.

Run `python3 ../02b-breadboard-silence/analyze.py` here with libfftw3.so.3 installed, followed by `python3 compare.py`. Each channel uses the median power of complete one-second Hann windows. Tone bands span ±1 Hz. Stereo summaries average channel values in dB. Positive drops in the table mean quieter tones. The CSV uses signed changes (02c minus 02b).
