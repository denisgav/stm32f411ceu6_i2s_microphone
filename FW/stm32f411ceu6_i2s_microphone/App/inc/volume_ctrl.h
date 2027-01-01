#pragma once
#include <stdint.h>
#include <stdbool.h>

// UAC2 master volume in signed 8.8 dB, 91 settings including both endpoints.
#define CENTER_VOLUME_INDEX 90
#define ENC_NUM_OF_FP_BITS 8
#define ENCODE_DB(x) ((uint16_t)((x) * 256))
#define DEFAULT_VOLUME 0
#define MIN_VOLUME (-CENTER_VOLUME_INDEX)
#define MAX_VOLUME 0
#define VOLUME_RESOLUTION 1
#define MIN_VOLUME_ENC ENCODE_DB(MIN_VOLUME)
#define MAX_VOLUME_ENC ENCODE_DB(MAX_VOLUME)
#define VOLUME_RESOLUTION_ENC ENCODE_DB(VOLUME_RESOLUTION)

uint16_t vol_to_db_convert(bool channel_mute, uint16_t channel_volume);
uint16_t vol_to_db_convert_enc(bool channel_mute, uint16_t channel_volume);
