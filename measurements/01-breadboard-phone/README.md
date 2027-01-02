# Run 01 · Phone speaker and solderless breadboard

**All microphones drew power from the Black Pill development board’s 3.3 V rail.** The dedicated microphone LDO is planned for the PCB. Shared supply noise is a possible contributor. These recordings alone cannot establish its contribution.

[Interactive plots](microphone-baseline.html) · [Sweep data](sweep.csv) · [Channel measurements](channels.csv) · [Reference](../mic-test-40s.wav)

Original recordings, all stereo PCM at 48 kHz and 16 bits per sample, are [INMP441](orig_inmp441.wav), [ICS-43434](orig_ics43434.wav) and [SPH0645](orig_sph0645.wav). Only one SPH0645 was fitted. Its signal is on the left in this recording. The right channel is intentionally silent. Exact speaker level, distance, recording gain and host processing settings were not logged.

## Results

| Microphone | 1 kHz tone (dBFS) | Quiet (dBFS) | Margin (dB) | Tone THD |
|---|---:|---:|---:|---:|
| INMP441 | −44.3 | −82.4 | 38.1 | 0.17% |
| ICS-43434 | −41.7 | −72.0 | 30.3 | 0.17% |
| SPH0645 | −45.7 | −80.6 | 34.9 | 1.57% |

Stereo summaries average the two channel readings. Margin is the steady tone level minus the median background level across eleven one-second quiet windows, measured from 20 Hz to 20 kHz. THD uses harmonics 2–10 over eight half-second windows. The speaker, room, background voices, board and capture path all influence these results. The phone test cannot establish calibrated sensitivity, microphone self-noise or intrinsic distortion.

## Conclusions and follow-up

- **INMP441** had the greatest tone-to-background margin and negligible DC offset. Use it as a reference for repeat tests. The right channel was 1.4 dB louder at 1 kHz.
- **ICS-43434** had the strongest tone, with both channels matching within 0.1 dB. Background was roughly 10 dB higher than INMP441. Slow baseline movement was largest on the right. Check whether it persists with the second speaker and with playback off.
- **SPH0645** averaged −1,840 signed 16-bit counts, about −5.6% of full scale. It showed a 50 Hz component and the highest measured harmonic distortion. Repeat with the second speaker and check I²S alignment before attributing distortion to the microphone.
- **Timing** was consistent during the steady tone at about 999.90 Hz across inputs. No digital clipping was found. After aligning segment ends, the tone and pink noise started approximately 0.40 s late for INMP441, 0.47 s for ICS-43434 and 0.23 s for SPH0645. Check playback with a second recorder beside the board. The delay alone does not establish USB packet loss.
- **Firmware experiments** should follow the unprocessed comparison. Test a 20 Hz high-pass filter per channel before gain, then try adjustable gain starting at +12 dB while monitoring peaks and RMS. Preserve unfiltered captures. Avoid deriving EQ from the phone sweep.
