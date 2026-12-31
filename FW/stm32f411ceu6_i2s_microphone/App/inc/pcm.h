#pragma once
#include <stdint.h>

// I2S DR supplies the most significant halfword first. Discard the
// low padding byte before scaling, then serialize signed PCM little endian.
static inline unsigned pack_sample(uint8_t *out, uint16_t hi, uint16_t lo,
                                   unsigned bits, int32_t gain_q16) {
    int32_t sample = (int16_t)hi * 256 + (lo >> 8);
    sample = (int32_t)(((int64_t)sample * gain_q16) >> 16);
    if (bits == 16) sample >>= 8;
    out[0] = sample;
    out[1] = sample >> 8;
    if (bits == 24) out[2] = sample >> 16;
    return bits / 8;
}
