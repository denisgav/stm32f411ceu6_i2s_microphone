#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool down;
    uint8_t count;
} button_t;

// Four consecutive 5 ms samples to accept either edge. One event per press.
static inline bool button_pressed(button_t *key, bool down) {
    if (down == key->down) {
        key->count = 0;
    } else if (++key->count == 4) {
        key->count = 0;
        key->down = down;
        return down;
    }
    return false;
}

// Raw I2S samples are signed, left aligned in a 32-bit slot.
static inline bool near_clip(uint32_t word) {
    const int32_t limit = 0x72140000; // approximately -1 dBFS
    return (int32_t)word >= limit || (int32_t)word <= -limit;
}

typedef struct {
    uint32_t since;
    bool on;
} indicator_t;

static inline bool hold_led(indicator_t *led, bool event, uint32_t now, unsigned ms) {
    if (event) {
        led->since = now;
        led->on = true;
    } else if (now - led->since >= ms) {
        led->on = false;
    }
    return led->on;
}
