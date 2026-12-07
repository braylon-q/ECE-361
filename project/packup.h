#pragma once
#include <stdint.h>
#include "fsm.h"

uint32_t pack_status(state_t state, uint32_t leds, int crossing_requested);

uint32_t get_field(uint32_t word, int pos, int width);

uint32_t set_field(uint32_t word, int pos, int width, uint32_t value);