"""Check actual linked descriptors and startup vectors after building."""
from pathlib import Path
import subprocess
import sys
import struct

build = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[4] / 'build' / 'blackpill'
image = (build / 'mic.bin').read_bytes()
symbols = {}
for line in subprocess.check_output(['arm-none-eabi-nm', '-S', build / 'stm32f411ceu6_i2s_microphone.elf'], text=True).splitlines():
    fields = line.split()
    if len(fields) == 4:
        symbols[fields[3]] = (int(fields[0], 16), int(fields[1], 16))

def data(name):
    addr, size = symbols[name]
    offset = addr - 0x08000000
    return image[offset:offset+size]

for irq, name in [(15,'SysTick_Handler'), (16+67,'OTG_FS_IRQHandler'),
                  (11,'SVC_Handler'), (14,'PendSV_Handler'), (16+28,'TIM2_IRQHandler')]:
    assert struct.unpack_from('<I', image, 4*irq)[0] == symbols[name][0] | 1

for name in ('vTaskStartScheduler', 'usb_task', 'capture_task', 'display_task',
             'ssd1306_UpdateScreen', 'vol_to_db_convert_enc', 'ringbuf_push', 'ringbuf_pop'):
    assert name in symbols, name

assert data('desc_device')[8:12] == bytes.fromhex('fe ca 2e 40')
cfg = data('desc_configuration')
assert int.from_bytes(cfg[2:4], 'little') == len(cfg)
eps, formats = [], []
while cfg:
    size = cfg[0]
    assert 2 <= size <= len(cfg)
    if cfg[1] == 5:
        eps.append((cfg[2], int.from_bytes(cfg[4:6], 'little')))
    if cfg[1:4] == bytes([36,2,1]) and size == 6:
        formats.append(tuple(cfg[4:6]))
    cfg = cfg[size:]
assert formats == [(2,16), (3,24)], formats
assert eps == [(0x82,6), (0x81,196), (0x81,294)], eps
print('PASS: vectors, USB identity, stereo formats and endpoint sizes')
