#include "main.h"
#include "microphone.h"
#include "usb_microphone.h"
#include "pcm.h"
#include "peripherals.h"
#include "volume_ctrl.h"
#include "ring_buf.h"
#include "FreeRTOS.h"
#include "task.h"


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
static int16_t volume_db256;
// 512 stereo frames plus the empty slot required by ringbuf.
static uint32_t samples[2 * 512 + 1];
static ring_buf_t fifo;
volatile uint32_t capture_dropped_frames;
static volatile uint16_t dma_words[1024];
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
    dma->M0AR = (uint32_t)dma_words;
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

// Only the USB task changes the source or rate. Suspend scheduling briefly
// while both DMA and the producer cursor are reset. USB IRQs remain enabled.
static void restart(unsigned input, unsigned hz) {
    vTaskSuspendAll();
    capture_stop();
    selected = input;
    rate = hz;
    ringbuf_init(&fifo, samples, sizeof samples);
    capture_start();
    xTaskResumeAll();
}

static void set_rate(uint32_t hz) {
    if (rate != hz) restart(selected, hz);
}
static void set_bits(uint8_t value) {
    bits = value;
    ringbuf_discard(&fifo);
}

static void set_mute(int8_t channel, int8_t muted) {
    (void)channel;
    (void)muted;
    // Never replay queued audio across a mute boundary.
    ringbuf_discard(&fifo);
}

static void set_volume(int8_t channel, int16_t db) {
    (void)channel;
    volume_db256 = db;
}

// Highest-priority thread. Only this thread advances the DMA read cursor.
// Transfer complete stereo frames or drop both channels on overflow.
void capture_task(void) {
    __HAL_RCC_DMA2_CLK_ENABLE();
    ringbuf_init(&fifo, samples, sizeof samples);
    capture_start();
    for (;;) {
        vTaskDelay(1);
        unsigned head = (1024 - inputs[selected].dma->NDTR) & 1020;
        if ((int32_t)(HAL_GetTick() - ready_at) >= 0) warming = false;
        while (cursor != head) {
            if (ringbuf_available_space(&fifo) >= 2 * sizeof(uint32_t)) {
                for (unsigned ch = 0; ch < 2; ++ch) {
                    unsigned i = cursor + 2 * ch;
                    uint32_t word = ((uint32_t)dma_words[i] << 16) | dma_words[i+1];
                    ringbuf_push(&fifo, warming ? 0 : word);
                }
            } else {
                ++capture_dropped_frames;
            }
            cursor = (cursor + 4) & 1023;
        }
    }
}

static void pump(void) {
    if (!usb_microphone_streaming()) {
        ringbuf_discard(&fifo);
        return;
    }
    unsigned frames = ringbuf_available_data(&fifo) / (2 * sizeof(uint32_t));
    unsigned room = tu_fifo_remaining(tud_audio_get_ep_in_ff()) / (2 * (bits / 8));
    if (frames > room) frames = room;
    // Allow a second millisecond of audio to catch up after a delayed wake.
    if (frames > 96) frames = 96;
    if (!frames) return;
    uint8_t pcm[96 * 6];
    unsigned n = 0;
    uint16_t q15 = vol_to_db_convert_enc(usb_microphone_is_muted(), volume_db256);
    int32_t scale = q15 == 0x7fff ? 65536 : q15 * 2;
    for (unsigned i = 0; i < frames * 2; ++i) {
        uint32_t word;
        if (!ringbuf_pop(&fifo, &word)) return;
        n += pack_sample(pcm + n, word >> 16, (uint16_t)word, bits, scale);
    }
    tud_audio_write(pcm, n);
}

static bool pressed(unsigned key, bool down) {
    static uint8_t history[2];
    history[key] = (history[key] << 1) | down;
    return history[key] == 0x0f;
}

static void usb_init(void) {
    // TinyUSB queues events from the interrupt through FreeRTOS.
    HAL_NVIC_SetPriority(OTG_FS_IRQn, 6, 0);
    usb_microphone_set_current_resolution_set_handler(set_bits);
    usb_microphone_set_current_sample_rate_set_handler(set_rate);
    usb_microphone_set_volume_set_handler(set_volume);
    usb_microphone_set_mute_set_handler(set_mute);
    usb_microphone_init();
}

static void poll_controls(void) {
    static uint32_t last;
    uint32_t now = HAL_GetTick();
    if (now - last < 5) return;
    last = now;
    if (pressed(0, HAL_GPIO_ReadPin(BTN_NEXT_MIC_GPIO_Port, BTN_NEXT_MIC_Pin) == GPIO_PIN_RESET)) {
        restart((selected + 1) % 3, rate);
    }
    if (pressed(1, HAL_GPIO_ReadPin(BTN_MUTE_GPIO_Port, BTN_MUTE_Pin) == GPIO_PIN_RESET))
        usb_microphone_toggle_mute();
    bool muted = usb_microphone_is_muted();
    display_state_t state = {
        .input = selected, .rate = rate, .bits = bits,
        .volume_db = volume_db256 / 256, .muted = muted,
        .streaming = usb_microphone_streaming()
    };
    display_publish(&state);
    HAL_GPIO_WritePin(LED_MUTE_GPIO_Port, LED_MUTE_Pin, muted);
    HAL_GPIO_WritePin(LED_MIC1_GPIO_Port, LED_MIC1_Pin, selected == 0);
    HAL_GPIO_WritePin(LED_MIC2_GPIO_Port, LED_MIC2_Pin, selected == 1);
    HAL_GPIO_WritePin(LED_MIC3_GPIO_Port, LED_MIC3_Pin, selected == 2);
    bool usb = tud_mounted() && !tud_suspended() &&
               (usb_microphone_streaming() || now % 1000 < 500);
    HAL_GPIO_WritePin(LED_ONBOARD_GPIO_Port, LED_ONBOARD_Pin, !usb);
}

void usb_task(void) {
    usb_init();
    for (;;) {
        usb_microphone_task();
        poll_controls();
        pump();
    }
}
