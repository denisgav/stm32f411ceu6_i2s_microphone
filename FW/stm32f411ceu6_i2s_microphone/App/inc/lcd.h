#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    unsigned input, rate, bits;
    int volume_db;
    bool muted, streaming;
} display_state_t;

void display_queue_init(void);
void display_publish(const display_state_t *state);
void display_task(void);
