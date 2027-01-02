# Run 02g · Timed OLED test with ICS-43434

The 130 Hz tone and harmonics followed the lit display. Repeated I²C transfers were unnecessary to sustain them. Switching the panel off by command returned the tones to background levels while the hardware stayed connected.

![Recorded interference over time](timeline.svg)

[Original WAV](final_experiment.wav) · [Channel measurements](phases.csv) · [One-second data](timeline.csv) · [Analysis](analyze.py)

| Inferred state | WAV interval analyzed | 130 Hz | 260 Hz | 390 Hz | 520 Hz | 20 Hz–20 kHz |
|---|---|---:|---:|---:|---:|---:|
| Blank | 8–18 s | −104.7 | −109.0 | −108.1 | −114.9 | −76.7 |
| Static image | 20–47 s | −76.3 | −85.7 | −87.7 | −78.6 | −69.8 |
| Same image resent at 4 Hz | 50–77 s | −76.3 | −85.7 | −87.7 | −78.6 | −69.6 |
| Display off by command | 80–108 s | −105.8 | −108.3 | −108.2 | −114.1 | −73.1 |

The 122.11 s file contains a switch transient near 3.5 s. The sustained 520 Hz component starts around 18.5 s and ends around 78.2 s, consistent with the two lit intervals together. The firmware timer apparently started before the recorded switch. Its exact trigger is unknown. The static-to-refresh boundary near 48.2 s is inferred from the programmed timing, without an independent I²C trace. Analysis excludes startup and boundary windows.

The four harmonics changed by less than 0.1 dB each between lit phases. The 130 and 520 Hz bands dropped 29.5 and 35.5 dB respectively after the off command. Other low-frequency noise persisted, particularly on the right. Total background did not fully return to its initial level.

For a quiet recording mode, test switching the panel off during capture. To retain a visible display, compare the existing supply with a dedicated microphone LDO using the same image, board and gain. The coupling path and LDO benefit remain unverified.

Run `python3 -B analyze.py` here using the 02b FFT helper and libfftw3.so.3. Input is 48 kHz stereo 32-bit PCM. Results are dBFS using one-second Hann windows, ±1 Hz around each tone, median levels per channel then the mean of the channel readings in dB. Intervals exclude the end timestamp.

The temporary firmware used a one-shot sequence triggered by unmuted ICS-43434 USB streaming. It waited 30 s, initialized and drew once, began 120 framebuffer transfers at 250 ms intervals at 60 s, and issued display off at 90 s. The pre-test source was restored after capture.
