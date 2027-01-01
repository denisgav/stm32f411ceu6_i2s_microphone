"""Drive the STM32 OLED driver with a fake I2C peripheral and a timeout."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

driver = Path(__file__).resolve().parents[1] / 'ssd1306'
with TemporaryDirectory() as directory:
    tmp = Path(directory)
    (tmp / '_ansi.h').write_text('#define _BEGIN_STD_C\n#define _END_STD_C\n')
    (tmp / 'stm32f4xx_hal_gpio.h').touch()
    (tmp / 'cmsis_os2.h').write_text('void osDelay(unsigned ticks);\n')
    (tmp / 'stm32f4xx_hal.h').write_text('''
typedef int I2C_HandleTypeDef;
typedef enum {HAL_OK, HAL_TIMEOUT} HAL_StatusTypeDef;
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *, unsigned, unsigned,
                                     unsigned, uint8_t *, unsigned, unsigned);
''')
    (tmp / 'test.c').write_text('''
#include "ssd1306_fonts.h"
#include <assert.h>
I2C_HandleTypeDef hi2c1;
static unsigned calls, pages, fail_at, pixels;
void osDelay(unsigned ticks) { assert(ticks == 100); }
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *bus, unsigned address,
        unsigned reg, unsigned width, uint8_t *data, unsigned len, unsigned timeout) {
    assert(bus == &hi2c1 && address == 0x78 && timeout == 20 && width == 1);
    if (++calls == fail_at) return HAL_TIMEOUT;
    if (reg == 0x40) {
        assert(len == 128);
        pages++;
        for (unsigned i = 0; i < len; ++i) pixels |= data[i];
    } else assert(reg == 0 && len == 1);
    return HAL_OK;
}
int main(void) {
    fail_at = 3;
    ssd1306_Init();
    assert(ssd1306_Status() == HAL_TIMEOUT && calls == 3);
    ssd1306_Init();
    assert(ssd1306_Status() == HAL_OK && pages == 8);
    ssd1306_WriteString("ICS-43434", Font_11x18, White);
    ssd1306_UpdateScreen();
    assert(pages == 16 && pixels);
    fail_at = calls + 4;
    ssd1306_UpdateScreen();
    assert(ssd1306_Status() == HAL_TIMEOUT && calls == fail_at);
}
''')
    run(['gcc', '-std=c11', '-Wall', '-Werror', '-I', tmp, '-I', driver / 'Inc',
         tmp / 'test.c', *sorted((driver / 'Src').glob('*.c')), '-lm',
         '-o', tmp / 'test'], check=True)
    run([tmp / 'test'], check=True, timeout=5)
print('PASS: OLED initialization, text, eight pages, timeout and recovery')
