#include "main.h"
#include "peripherals.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "ssd1306_fonts.h"
#include <stdio.h>

static QueueHandle_t updates;
#if ENABLE_SD_CARD
static SD_HandleTypeDef card;
static bool sd_ready;
#endif

void display_queue_init(void) {
    updates = xQueueCreate(1, sizeof(display_state_t));
    if (!updates) Error_Handler();
}

void display_publish(const display_state_t *state) {
    static display_state_t previous;
    if (previous.input == state->input && previous.rate == state->rate &&
        previous.bits == state->bits && previous.volume_db == state->volume_db &&
        previous.muted == state->muted && previous.streaming == state->streaming)
        return;
    previous = *state;
    xQueueOverwrite(updates, state);
}

static void draw(const display_state_t *state) {
    static char *const names[] = {"INMP441", "ICS-43434", "SPH0645"};
    char text[32];
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString(names[state->input], Font_11x18, White);
    snprintf(text, sizeof text, "%u kHz   %u bit", state->rate / 1000, state->bits);
    ssd1306_SetCursor(0, 22);
    ssd1306_WriteString(text, Font_7x10, White);
    snprintf(text, sizeof text, "%s   %d dB", state->muted ? "MUTED" : "GAIN", state->volume_db);
    ssd1306_SetCursor(0, 37);
    ssd1306_WriteString(text, Font_7x10, White);
    ssd1306_SetCursor(0, 54);
    ssd1306_WriteString(state->streaming ? "USB STREAM" : "USB IDLE", Font_6x8, White);
#if ENABLE_SD_CARD
    ssd1306_SetCursor(86, 54);
    ssd1306_WriteString(sd_ready ? "SD OK" : "SD --", Font_6x8, White);
#endif
    ssd1306_UpdateScreen();
}

void display_task(void) {
#if ENABLE_SD_CARD
    __HAL_RCC_SDIO_CLK_ENABLE();
    card.Instance = SDIO;
    card.Init.BusWide = SDIO_BUS_WIDE_1B;
    card.Init.ClockDiv = 2; // 12 MHz after identification
    sd_ready = HAL_SD_Init(&card) == HAL_OK &&
               HAL_SD_ConfigWideBusOperation(&card, SDIO_BUS_WIDE_4B) == HAL_OK;
#endif

    display_state_t state;
    xQueueReceive(updates, &state, portMAX_DELAY);
    for (;;) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, SSD1306_I2C_ADDR, 2, 20) == HAL_OK) {
            ssd1306_Init();
            while (ssd1306_Status() == HAL_OK) {
                draw(&state);
                if (ssd1306_Status() != HAL_OK) break;
                xQueueReceive(updates, &state, portMAX_DELAY);
            }
        }
        // Re-probe a missing panel once per second, using only the latest state.
        vTaskDelay(pdMS_TO_TICKS(1000));
        xQueueReceive(updates, &state, 0);
    }
}
