#include "main.h"
#include "microphone.h"
#include "usb_microphone.h"
#include "pcm.h"
#include "peripherals.h"

uint32_t tusb_time_millis_api(void) { return HAL_GetTick(); }
void OTG_FS_IRQHandler(void) { tud_int_handler(0); }

typedef struct {
    SPI_TypeDef *spi;
    DMA_Stream_TypeDef *dma;
    unsigned channel, clear_flags, reset;
} input_t;

// Only one stream runs. SPI1 and SPI4 can therefore share stream 0.
static const input_t inputs[] = {
    {SPI1, DMA2_Stream0, 3, 0x3d, RCC_APB2RSTR_SPI1RST},
    {SPI4, DMA2_Stream0, 4, 0x3d, RCC_APB2RSTR_SPI4RST},
    {SPI5, DMA2_Stream3, 2, 0x3d << 22, RCC_APB2RSTR_SPI5RST}
};
static unsigned selected, rate = 48000, bits = 16;
static int32_t gain = 65536;
static volatile uint16_t ring[1024];
static unsigned cursor;
static uint32_t ready_at;
static bool warming;

static void capture_start(void) {
    const input_t *in = &inputs[selected];
    DMA_Stream_TypeDef *dma = in->dma;
    SPI_TypeDef *spi = in->spi;
    RCC->APB2RSTR |= in->reset;
    RCC->APB2RSTR &= ~in->reset;
    // PLLI2S = 25 MHz / 15 * 188 / 3. At 32 kHz the divider is odd.
    uint32_t clock = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_I2S);
    unsigned div = (clock + 32u * rate) / (64u * rate);
    spi->I2SPR = div / 2 | ((div & 1u) ? SPI_I2SPR_ODD : 0);
    spi->I2SCFGR = SPI_I2SCFGR_I2SMOD | SPI_I2SCFGR_I2SCFG |
                   SPI_I2SCFGR_CHLEN | SPI_I2SCFGR_DATLEN_0;
    DMA2->LIFCR = in->clear_flags;
    dma->PAR = (uint32_t)&spi->DR;
    dma->M0AR = (uint32_t)ring;
    dma->NDTR = 1024;
    dma->CR = (in->channel << DMA_SxCR_CHSEL_Pos) | DMA_SxCR_MINC |
              DMA_SxCR_PSIZE_0 | DMA_SxCR_MSIZE_0 | DMA_SxCR_CIRC | DMA_SxCR_EN;
    cursor = 0;
    warming = true;
    ready_at = HAL_GetTick() + 150; // allow microphones to wake after clock stop
    spi->CR2 = SPI_CR2_RXDMAEN;
    spi->I2SCFGR |= SPI_I2SCFGR_I2SE;
}

static void capture_stop(void) {
    const input_t *in = &inputs[selected];
    in->spi->I2SCFGR &= ~SPI_I2SCFGR_I2SE;
    in->dma->CR &= ~DMA_SxCR_EN;
    while (in->dma->CR & DMA_SxCR_EN) {}
}

static void set_rate(uint32_t hz) {
    if (rate == hz) return;
    capture_stop();
    rate = hz;
    capture_start();
}
static void set_bits(uint8_t value) { bits = value; }
static void set_volume(int8_t channel, int16_t db) {
    (void)channel;
    // One -1 dB step is 10^(-1/20). Keep extra precision down to -90 dB.
    uint32_t value = 1u << 30;
    for (; db < 0; db += 256) value = ((uint64_t)value * 58410) >> 16;
    gain = (value + 8192) >> 14;
}

static void pump(void) {
    unsigned head = (1024 - inputs[selected].dma->NDTR) & 1020;
    if (!usb_microphone_streaming()) {
        cursor = head;
        return;
    }
    unsigned frames = ((head - cursor) & 1023) / 4;
    if (frames < 8) return;
    if (frames > 48) frames = 48;
    unsigned bytes = frames * 2 * (bits / 8);
    if (tu_fifo_remaining(tud_audio_get_ep_in_ff()) < bytes) return;
    uint8_t pcm[48 * 6];
    unsigned n = 0;
    if ((int32_t)(HAL_GetTick() - ready_at) >= 0) warming = false;
    int32_t scale = usb_microphone_is_muted() || warming ? 0 : gain;
    for (unsigned i = 0; i < frames * 2; i++) {
        n += pack_sample(pcm + n, ring[cursor], ring[cursor + 1], bits, scale);
        cursor = (cursor + 2) & 1023;
    }
    tud_audio_write(pcm, n);
}

static bool pressed(unsigned key, bool down) {
    static uint8_t history[2];
    history[key] = (history[key] << 1) | down;
    return history[key] == 0x0f;
}

void microphone_init(void) {
    __HAL_RCC_DMA2_CLK_ENABLE();
    peripherals_init();
    capture_start();
    usb_microphone_set_current_resolution_set_handler(set_bits);
    usb_microphone_set_current_sample_rate_set_handler(set_rate);
    usb_microphone_set_volume_set_handler(set_volume);
    usb_microphone_init();
}

void microphone_poll(void) {
    static uint32_t last;
    usb_microphone_task();
    pump();
    uint32_t now = HAL_GetTick();
    if (now - last < 5) return;
    last = now;
    if (pressed(0, HAL_GPIO_ReadPin(BTN_NEXT_MIC_GPIO_Port, BTN_NEXT_MIC_Pin) == GPIO_PIN_RESET)) {
        capture_stop();
        selected = (selected + 1) % 3;
        capture_start();
    }
    if (pressed(1, HAL_GPIO_ReadPin(BTN_MUTE_GPIO_Port, BTN_MUTE_Pin) == GPIO_PIN_RESET))
        usb_microphone_toggle_mute();
    bool muted = usb_microphone_is_muted();
    display_update(selected, muted);
    HAL_GPIO_WritePin(LED_MUTE_GPIO_Port, LED_MUTE_Pin, muted);
    HAL_GPIO_WritePin(LED_MIC1_GPIO_Port, LED_MIC1_Pin, selected == 0);
    HAL_GPIO_WritePin(LED_MIC2_GPIO_Port, LED_MIC2_Pin, selected == 1);
    HAL_GPIO_WritePin(LED_MIC3_GPIO_Port, LED_MIC3_Pin, selected == 2);
    bool usb = tud_mounted() && !tud_suspended() &&
               (usb_microphone_streaming() || now % 1000 < 500);
    HAL_GPIO_WritePin(LED_ONBOARD_GPIO_Port, LED_ONBOARD_Pin, !usb);
}
