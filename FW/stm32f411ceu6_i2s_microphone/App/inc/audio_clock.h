#pragma once
#include <stdint.h>
#include <stdbool.h>

// Black Pill 25 MHz HSE. The default family mirrors CubeMX startup.
typedef struct {
    uint16_t m, n, r;
} audio_pll_t;

static inline bool audio_441_family(uint32_t hz) {
    return hz == 44100 || hz == 22050;
}

static inline audio_pll_t audio_pll(uint32_t hz) {
    return audio_441_family(hz) ? (audio_pll_t){25, 429, 4}
                                : (audio_pll_t){15, 188, 3};
}

// Two 32-bit slots per stereo frame, MCLK disabled.
static inline unsigned audio_divider(uint32_t clock, uint32_t hz) {
    return (clock + 32u * hz) / (64u * hz);
}
