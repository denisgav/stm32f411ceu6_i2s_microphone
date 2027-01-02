# Black Pill stereo USB microphone

The STM32F411CEU6 selects one of three stereo pairs and presents a single
TinyUSB UAC2 microphone. Each pair needs **two** microphones of the same type.
The firmware starts on INMP441 at 48 kHz. It accepts 16, 22.05, 24, 32, 44.1 and 48 kHz
with signed 16-bit or packed 24-bit stereo PCM. USB resolution describes the
container. Effective microphone resolution depends on the part.

[Microphone measurements and repeat-test procedure](measurements/README.md)

## CubeMX and VS Code

1. Open [the project](FW/stm32f411ceu6_i2s_microphone/stm32f411ceu6_i2s_microphone.ioc)
   in STM32CubeMX 6.19.0. Keep CMake and **Keep User Code when re-generating** enabled.
   Use **Generate Code** after changing the pinout or peripherals.
2. Open the repository root in VS Code. Press **Ctrl+Shift+B** to configure
   and build the Debug image. The tasks use the generated Arm GCC toolchain.
3. Connect an ST-LINK to SWDIO (PA13), SWCLK (PA14), ground and target
   voltage reference following your probe pinout. Power the board by USB.
   Run **Terminal → Run Task → Flash Black Pill (ST-LINK SWD)**. This builds,
   programs the ELF with STM32CubeProgrammer, verifies it and resets the MCU.
   The task assumes the local Linux CubeProgrammer installation and one probe.

CubeMX generates startup, clocks, pin setup and HAL initialization.
Keep application edits in [App](FW/stm32f411ceu6_i2s_microphone/App) or USER CODE blocks. The generated
top-level CMakeLists.txt includes App once. TinyUSB owns OTG_FS and its
interrupt at priority 6. Leave the ST USB device stack and Cube-generated
OTG_FS interrupt handler disabled. Keep FreeRTOS CMSIS-RTOS v2 enabled,
SysTick at 1 kHz for FreeRTOS and TIM2 as the HAL time base. Keep the three
receivers in Philips master receive mode with 24-bit data and 32-bit slots.

## Audio and display tasks

| FreeRTOS thread | Priority | Work |
| --- | --- | --- |
| captureTask | High | Poll circular DMA every millisecond and push complete stereo frames into the ring buffer |
| usbTask | Above normal | Service TinyUSB, apply master volume and mute, send PCM, poll controls and drive LEDs |
| displayTask | Normal | Initialize the SSD1306 and refresh the latest status over I²C1 |

The ring buffer and gain table come from the Pico project's common library.
The ring uses atomic indices and holds 512 stereo frames (10.7 ms at 48 kHz).
Overflow drops a whole frame and increments `capture_dropped_frames`. The
signed UAC2 gain range is −90 to 0 dB in 1 dB steps. Mute sends zeros.
The USB task pauses task scheduling briefly when changing I²S source or
rate, resets the DMA cursor and discards stale samples.

The display driver is the local STM32F401 headset version of
[stm32-ssd1306](https://github.com/afiskon/stm32-ssd1306), adapted for
bounded I²C writes. The USB task overwrites a one-item status queue without
waiting for the panel. The display task retries failed connections after
one second. Probe and refresh timing should be checked on the breadboard.

## Build and check from a terminal

Use Arm GNU Toolchain with newlib, CMake, Ninja, STM32CubeF4 1.28.3 and
[TinyUSB](https://github.com/hathach/tinyusb/tree/40b179720fc349e534452040b242c9c575a9a038)
at commit 40b179720fc349e534452040b242c9c575a9a038. The default paths match
this workstation. Override the TinyUSB path with
-DTINYUSB=/path/to/tinyusb if needed.

```sh
project=FW/stm32f411ceu6_i2s_microphone
cmake -S "$project" -B build/blackpill -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/$project/cmake/gcc-arm-none-eabi.cmake"
cmake --build build/blackpill
python3 $project/App/tests/control_host_test.py
python3 $project/App/tests/image.py
python3 $project/App/tests/display_host_test.py
gcc -std=c11 -O2 -pthread -Wall -Werror -I$project/App/inc $project/App/tests/audio.c \
  $project/App/src/ring_buf.c $project/App/src/volume_ctrl.c -o build/test_audio && build/test_audio
gcc -Wall -Werror -I$project/App/inc $project/App/tests/pcm.c -o build/test_pcm && build/test_pcm
```

The ELF contains debug symbols. The raw build/blackpill/mic.bin image starts at
0x08000000. The TinyUSB queue requires -fno-strict-aliasing with the tested
compiler. Run the image test after toolchain changes.

USB descriptors, controls and host tests derive from the local
rpi_usb_sound_card/stereo_microphone_i2s_uac2 project. The port uses a
chip UID serial and development VID/PID CAFE:402E. Obtain an assigned ID
before distribution. The configuration declares 100 mA. Measure the whole
assembly including SD current before relying on USB power or changing this
descriptor. USB suspend power compliance has not been tested.

## Carrier connections

Check your board revision against the [Black Pill schematic](https://stm32-base.org/assets/pdf/boards/original-schematic-STM32F411CEU6_WeAct_Black_Pill_V2.0.pdf).
Use a board with a 25 MHz HSE and **no optional SPI flash fitted**. Flash
shares lines with I2S1 and BTN_VOL_DOWN. The main PLL runs the core at 96 MHz and
USB at 48 MHz. Reserve PA13 and PA14 for SWD.

| Function | Black Pill pins |
| --- | --- |
| INMP441 pair, I2S1 | WS PA4, BCLK PA5, data PA7 |
| ICS-43434 pair, I2S4 | WS PB12, BCLK PB13, data PA1 |
| SPH0645LM4H-B pair, I2S5 | WS PB1, BCLK PB0, data PA10 |
| LSE crystal | 32.768 kHz between PC14 (OSC32_IN) and PC15 (OSC32_OUT) |
| Spare | PA2, PA6 and PB2 (BOOT1, keep its pull-down) |
| SSD1306, 128×64, address 0x3C | I2C1 SCL PB8, SDA PB9 |
| USB FS via board connector | DM PA11, DP PA12, software VBUS override |
| LED_ONBOARD (USB) | PC13 active low, off when unmounted or suspended, blinking idle, solid streaming |
| LED_MIC1 | PA3, beside the INMP441 pair |
| LED_MIC2 | PB14, beside the ICS-43434 pair |
| LED_MIC3 | PB10, beside the SPH0645 pair |
| LED_MUTE | PB15, master mute active |
| LED_CLIP | PA8, raw input near full scale |
| LED_ERROR | PA9, capture or transfer fault |
| BTN_ONBOARD | PA0, onboard KEY, reserved for future use |
| BTN_NEXT_MIC | PA15, cycle input |
| BTN_MUTE | PB3, toggle master mute |
| BTN_VOL_DOWN | PB4, decrease master volume 1 dB |
| BTN_VOL_UP | PB5, increase master volume 1 dB |
| Spare UART | PB6 and PB7 reserved for USART1 |

### PCB routing

Place the switches and indicators in header order to reduce crossings.
On the Black Pill V2.0 header, the two groups are separated by PA10–PA12.

```text
PB12  PB13  PB14  [PB15  PA8   PA9]   PA10  PA11  PA12  [PA15  PB3   PB4   PB5]  PB6 ...
 WS4   CK4  MIC2  [MUTE  CLIP  ERR]    SD5   D−    D+   [NEXT  MUTE   −     + ]
                   status LEDs                            buttons
```

Use one normally open switch to ground per button. Internal pull-ups and
20 ms debounce are enabled. Volume changes once per press, from −90 to
0 dB, and the device notifies the USB host. At the default 0 dB, press
volume down first. Wire each external LED from GPIO through its own 1 kΩ
resistor to the anode, with the cathode grounded.

The source LED stays lit during mute. The clip indicator holds for 300 ms
when either input channel reaches approximately −1 dBFS before volume or
mute. The error LED holds for one second after a DMA stall, I²S overrun,
full audio ring or short USB audio write. Fatal HAL errors light it steadily.

Mute sends silence and keeps capture running. It is a software control
the host can reverse. Indicators show selection, not microphone health.

### Power and signal routing

- Check the Black Pill for a fitted 32.768 kHz crystal before adding parts.
  Use only one crystal with its matched load capacitors, close to the MCU.
  Keep PC14 and PC15 off long breadboard jumpers. LSE is independent of audio.
  Startup continues while LSE stabilizes. Check RCC_BDCR.LSERDY in the debugger.

- Use a dedicated low-noise 3.3 V LDO from a suitable 5 V supply for the
  six mics. Keep its output separate from the board 3V3 rail. Share a
  continuous ground plane. Follow the LDO datasheet for input and output
  capacitors and place 100 nF close to each microphone. Keep the display on a digital supply with adequate transient current.
- Strap one L/R or SELECT pin per pair low and the other high. Share the
  pair's WS, BCLK and data. Keep data separate between pairs. Provide a
  weak pull-down footprint on each data line and check breakout resistors.
  Verify the exact microphone variants, pin polarities and acoustic ports
  before PCB fabrication.
- Audio uses the Black Pill’s 25 MHz HSE. Keep BCLK and WS short over ground.
  Leave series termination footprints near clock drivers.
- Use I2C pull-ups to 3.3 V sized for 400 kHz, accounting for module pull-ups.
- PA9 and PA10 serve LED_ERROR and I2S5. Do not wire USB VBUS or ID to them.
  Use SWD without JTAG or trace so PA15, PB3 and PB4 remain available.

## I²S rate selection

CubeMX starts in the 48 kHz family. USB clock controls switch PLLI2S only
when crossing families. The MCU and USB clocks stay at 96 and 48 MHz.
Each I²S frame has 64 bit clocks. The divider is 2 × I2SDIV + ODD.

| Nominal rate (Hz) | PLLI2S M/N/R | Divider | Calculated rate (Hz) |
|---:|---|---:|---:|
| 16,000 | 15/188/3 | 102 | 15,999.455 |
| 22,050 | 25/429/4 | 76 | 22,049.753 |
| 24,000 | 15/188/3 | 68 | 23,999.183 |
| 32,000 | 15/188/3 | 51 | 31,998.911 |
| 44,100 | 25/429/4 | 38 | 44,099.507 |
| 48,000 | 15/188/3 | 34 | 47,998.366 |

These calculations exclude crystal tolerance. Keep the default settings
in App/inc/audio_clock.h synchronized with CubeMX. Test 48 → 44.1 → 22.05
→ 48 kHz using the ALSA hardware device to bypass software resampling.
Check WS for each requested rate and allow 150 ms for settling after each switch.

## Bench checks before PCB fabrication

1. Probe the selected pair’s BCLK and WS. At nominal 48 kHz expect
   about 3.0719 MHz and 47,998.4 Hz respectively.
   Only the selected pair is clocked. DMA2 stream 0 serves SPI1 or SPI4,
   stream 3 serves SPI5. Each start has a 150 ms settling interval.
2. Check selection and mute LEDs, then press volume down and up. Confirm
   the display and host control follow.
3. Check USB enumeration with `lsusb -v -d cafe:402e` and find the ALSA
   device with `arecord -l`. Record each pair using the actual card number,
   e.g. `arecord -D hw:2,0 -c2 -r48000 -f S24_3LE -d10 pair.wav`.
4. Confirm left/right separation, sign, noise floor and clock timing on each
   pair, especially SPH0645. Test S16_LE as well, all six rates, host volume,
   both mute paths, source changes and sustained capture. Check for missing
   frames under load. The DMA buffer can overrun if capture stalls for
   5.33 ms at 48 kHz. This is separate from software ring overflow.
5. Start with the OLED disconnected, record at 48 kHz, then repeat with
   the display attached and change host gain continuously. Check for audio
   gaps, USB dropouts and increases in `capture_dropped_frames` while streaming.
