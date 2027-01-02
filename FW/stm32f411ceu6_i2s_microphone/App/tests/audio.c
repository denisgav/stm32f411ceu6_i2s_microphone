#include "ring_buf.h"
#include "controls.h"
#include "audio_clock.h"
#include "volume_ctrl.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>

static ring_buf_t ring;
static uint32_t storage[33];
enum { COUNT = 250000 };

static void *produce(void *arg) {
    (void)arg;
    for (unsigned i = 0; i < COUNT; i++)
        while (!ringbuf_push(&ring, i)) {}
    return NULL;
}

static void test_clocks(void) {
    const unsigned rates[] = {16000, 22050, 24000, 32000, 44100, 48000};
    const unsigned dividers[] = {102, 76, 68, 51, 38, 34};
    for (unsigned i = 0; i < sizeof rates / sizeof rates[0]; i++) {
        audio_pll_t pll = audio_pll(rates[i]);
        // HAL truncates the input clock before multiplying.
        unsigned clock = 25000000u / pll.m * pll.n / pll.r;
        unsigned div = audio_divider(clock, rates[i]);
        assert(div == dividers[i]);
        double actual = 25000000.0 * pll.n / (pll.m * pll.r * 64 * div);
        double ppm = (actual / rates[i] - 1.0) * 1e6;
        printf("%u Hz: %.3f Hz (%+.2f ppm)\n", rates[i], actual, ppm);
        assert(ppm > -35 && ppm < 35);
    }
}

int main(void) {
    test_clocks();
    button_t key = {0};
    assert(!button_pressed(&key, true));
    assert(!button_pressed(&key, false));
    for (int i = 0; i < 20; i++) assert(button_pressed(&key, true) == (i == 3));
    for (int i = 0; i < 4; i++) assert(!button_pressed(&key, false));
    for (int i = 0; i < 4; i++) assert(button_pressed(&key, true) == (i == 3));
    assert(!near_clip(0) && !near_clip(0x7213ff00));
    assert(near_clip(0x72140000) && near_clip(0x80000000) && near_clip(0x7fffff00));
    indicator_t led = {0};
    assert(!hold_led(&led, false, 0, 300));
    assert(hold_led(&led, true, UINT32_MAX - 99, 300));
    assert(hold_led(&led, false, 199, 300));
    assert(!hold_led(&led, false, 200, 300));
    ringbuf_init(&ring, storage, sizeof storage);
    assert(ringbuf_available_space(&ring) == 128);
    for (unsigned i = 0; i < 32; ++i) assert(ringbuf_push(&ring, i));
    assert(ringbuf_is_full(&ring) && !ringbuf_push(&ring, 32));
    assert(ringbuf_available_data(&ring) == 128);
    ringbuf_discard(&ring);
    uint32_t value;
    assert(ringbuf_is_empty(&ring) && !ringbuf_pop(&ring, &value));
    pthread_t thread;
    assert(!pthread_create(&thread, NULL, produce, NULL));
    for (unsigned i = 0; i < COUNT; ++i) {
        while (!ringbuf_pop(&ring, &value)) {}
        assert(value == i);
    }
    assert(!pthread_join(thread, NULL));
    assert(ringbuf_is_empty(&ring));

    uint16_t prev = 0;
    for (int db = -90; db <= 0; ++db) {
        uint16_t gain = vol_to_db_convert_enc(false, ENCODE_DB(db));
        assert(gain >= prev && gain == vol_to_db_convert(false, db));
        assert(vol_to_db_convert_enc(true, ENCODE_DB(db)) == 0);
        prev = gain;
    }
    assert(prev == 32767);
    assert(vol_to_db_convert_enc(false, ENCODE_DB(-1)) == 0x7214);
    assert(vol_to_db_convert_enc(false, ENCODE_DB(-6)) == 0x4026);
    assert(vol_to_db_convert_enc(false, ENCODE_DB(-100)) == 1);
    puts("PASS: buttons, clip threshold, LED timing, ring capacity, concurrent FIFO wraparound, volume range and mute");
}
