# Run 02d · OLED connected with display updates disabled

The 130 Hz tone and its harmonics returned across all five active channels with the OLED reconnected and the display code disabled. The 130 Hz levels were within 2.1 dB of the first silence run. This strongly links the tones to the connected module or its wiring. Recurring firmware redraws are unnecessary for the effect under these conditions.

[Channel data](channels.csv) · [Comparison](comparison.csv) · [Spectrum](spectrum.csv) · [Baseline](../02b-breadboard-silence/README.md) · [Disconnected](../02c-no-lcd/README.md)

| Recording | 130 Hz baseline (dBFS) | Disconnected | Connected, updates disabled | 130 Hz rise vs disconnected | 520 Hz rise vs disconnected |
|---|---:|---:|---:|---:|---:|
| [ICS-43434](silence_no_lcd_update_ics43434.wav) | −76.2 | −103.4 | −74.2 | 29.3 dB | 34.5 dB |
| [INMP441](silence_no_lcd_update_inmp441.wav) | −93.2 | −114.0 | −91.4 | 22.6 dB | 15.4 dB |
| [SPH0645](silence_no_lcd_update_sph0645.wav) | −84.2 | −111.7 | −84.0 | 27.6 dB | 20.6 dB |

![Three-way comparison of harmonic levels](tones.svg)

The overall 20 Hz–20 kHz background changed much less than the individual tones. Compared with the disconnected run, ICS-43434 rose 2.4 dB, INMP441 fell 0.6 dB and SPH0645 rose 0.25 dB. The 50 Hz band fell by 4.5 and 6.1 dB on the stereo pairs. SPH0645 still averaged −1,852 equivalent signed 16-bit counts, about −5.65% of full scale. Its unused right channel was silent.

## Firmware and next test

The user confirmed the OLED was connected. In the working copy of [lcd.c](../../FW/stm32f411ceu6_i2s_microphone/App/src/lcd.c), display_task only delays. The device probe, ssd1306_Init and drawing calls were commented out. Panel state after flashing was unrecorded. This run cannot identify internal scanning, supply coupling, grounding or pickup through the wiring as the cause. The initial display state in run 02b and unchanged gain and supply across runs are assumed.

Use ICS-43434 for a controlled repeat. Fully power down between wiring changes, including any other source keeping the OLED powered. Keep the same firmware, gain, room, USB source and cable positions. Record 30 seconds each with the panel disconnected, connected only to VCC and GND, then connected with SDA and SCL as well. Log whether the screen lights up. If the tones return with power alone, signal lines are unnecessary for the effect. If only the full connection restores them, investigate signal wiring and pull-ups. To test a static lit panel separately, initialize and draw once after a cold start, then suspend redraws.

## Reproduction

Run `python3 ../02b-breadboard-silence/analyze.py` here with libfftw3.so.3 installed, followed by `python3 compare.py`. All recordings are 48 kHz stereo 32-bit PCM with 32 complete one-second windows. Each tone uses the median integrated power within ±1 Hz over Hann windows. Average active channels in dB. Differences use unrounded table inputs.
