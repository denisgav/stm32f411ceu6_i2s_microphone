#include "stm32f4xx_hal.h"
#include "peripherals.h"

#if ENABLE_SD_CARD
static SD_HandleTypeDef card;
static bool sd_ready;
#endif
extern I2C_HandleTypeDef hi2c1;
static bool oled_ready;
enum { OLED = 0x3c << 1 };

void I2C1_EV_IRQHandler(void) { HAL_I2C_EV_IRQHandler(&hi2c1); }
void I2C1_ER_IRQHandler(void) { HAL_I2C_ER_IRQHandler(&hi2c1); }

void peripherals_init(void) {
#if ENABLE_SD_CARD
    __HAL_RCC_SDIO_CLK_ENABLE();
    card.Instance = SDIO;
    card.Init.BusWide = SDIO_BUS_WIDE_1B;
    card.Init.ClockDiv = 2; // 12 MHz after identification
    sd_ready = HAL_SD_Init(&card) == HAL_OK &&
               HAL_SD_ConfigWideBusOperation(&card, SDIO_BUS_WIDE_4B) == HAL_OK;
#endif

    // Horizontal addressing, 128x64 panel with internal charge pump.
    uint8_t init[] = {0,0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
                      0x20,0,0xa1,0xc8,0xda,0x12,0x81,0x7f,0xd9,0xf1,
                      0xdb,0x40,0xa4,0xa6,0x21,0,127,0x22,0,7,0xaf};
    if (HAL_I2C_Master_Transmit(&hi2c1, OLED, init, sizeof init, 30) != HAL_OK) return;
    NVIC_SetPriority(I2C1_EV_IRQn, 8);
    NVIC_SetPriority(I2C1_ER_IRQn, 8);
    NVIC_EnableIRQ(I2C1_EV_IRQn);
    NVIC_EnableIRQ(I2C1_ER_IRQn);
    oled_ready = true;
}

// Five columns per glyph, drawn at double size.
static const char alphabet[] = " MIC123UTESDOK-";
static const uint8_t glyph[][5] = {
    {0}, {127,2,12,2,127}, {0,65,127,65,0}, {62,65,65,65,34},
    {0,66,127,64,0}, {98,81,73,73,70}, {34,65,73,73,54},
    {63,64,64,64,63}, {1,1,127,1,1}, {127,73,73,73,65},
    {38,73,73,73,50}, {127,65,65,34,28}, {62,65,65,65,62},
    {127,8,20,34,65}, {8,8,8,8,8}
};
static uint8_t screen[1025];
static void line(unsigned page, const char *s) {
    unsigned x = 8;
    while (*s) {
        unsigned index = 0;
        while (alphabet[index] && alphabet[index] != *s) ++index;
        if (!alphabet[index]) return;
        for (unsigned col = 0; col < 5; col++) {
            unsigned pixels = 0;
            for (unsigned b = 0; b < 7; b++)
                if (glyph[index][col] & (1 << b)) pixels |= 3u << (2*b);
            for (unsigned j = 0; j < 2; ++j, ++x) {
                screen[1 + 128 * page + x] = pixels;
                screen[1 + 128 * (page + 1) + x] = pixels >> 8;
            }
        }
        x += 2;
        s++;
    }
}

void display_update(unsigned input, bool muted) {
    static unsigned previous = 99;
    unsigned state = input + 3 * muted;
    if (!oled_ready || previous == state || HAL_I2C_GetState(&hi2c1) != HAL_I2C_STATE_READY) return;
    for (unsigned i = 1; i < sizeof screen; i++) screen[i] = 0;
    screen[0] = 0x40;
    line(0, (const char *[]){"MIC 1","MIC 2","MIC 3"}[input]);
    line(3, muted ? "MUTE" : "");
#if ENABLE_SD_CARD
    line(6, sd_ready ? "SD OK" : "SD --");
#endif
    if (HAL_I2C_Master_Transmit_IT(&hi2c1, OLED, screen, sizeof screen) == HAL_OK)
        previous = state;
}
