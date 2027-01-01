# Included by the CubeMX application target.
set(TINYUSB "$ENV{HOME}/pico/tinyusb" CACHE PATH "TinyUSB checkout")
set(T ${TINYUSB}/src)
set(DWC ${T}/portable/synopsys/dwc2)
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
  src/microphone.c src/peripherals.c src/usb_descriptors.c src/usb_microphone.c
  src/ring_buf.c src/volume_ctrl.c ssd1306/Src/ssd1306.c ssd1306/Src/ssd1306_fonts.c
  ${T}/tusb.c ${T}/common/tusb_fifo.c ${T}/device/usbd.c
  ${T}/class/audio/audio_device.c ${DWC}/dcd_dwc2.c ${DWC}/dwc2_common.c)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE inc ssd1306/Inc ${T})
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE CFG_TUSB_MCU=OPT_MCU_STM32F4)
# Preserve TinyUSB queue copies under optimization.
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -fno-strict-aliasing)

option(ENABLE_SD_CARD "Probe the optional four-bit SD card at startup" OFF)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE ENABLE_SD_CARD=$<BOOL:${ENABLE_SD_CARD}>)
