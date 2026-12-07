#include "packup.h"

/*
 * Parameters: current state, LED mask, and whether a crossing is requested.
 * Returns: status word with the specified state, signal, and request fields set.
 * Behavior: packs only bits 0 through 7, leaving all unused bits clear.
 */
uint32_t pack_status(state_t state, uint32_t leds, int crossing_requested)
{
    uint32_t status = 0;
    status = set_field(status, 0, 3, (uint32_t)state);
    status = set_field(status, 3, 1, get_field(leds, 0, 1));
    status = set_field(status, 4, 1, get_field(leds, 1, 1));
    status = set_field(status, 5, 1, get_field(leds, 2, 1));
    status = set_field(status, 6, 1, get_field(leds, 3, 1));
    status = set_field(status, 7, 1, crossing_requested ? 1u : 0u);
    return status;
}

/*
 * Parameters: a 32-bit word and the bit position and width of a field.
 * Returns: the field shifted down to bit 0, or 0 for an invalid range.
 * Behavior: extracts the requested bit field without changing the source word.
 */
uint32_t get_field(uint32_t word, int pos, int width)
{
    if (pos < 0 || width <= 0 || pos >= 32 || width > 32 - pos) {
        return 0;
    }

    uint32_t mask = width == 32 ? UINT32_MAX : (1u << width) - 1u;
    return (word >> pos) & mask;
}

/*
 * Parameters: a word, field position and width, and the replacement value.
 * Returns: the word with that field replaced, or the original word if invalid.
 * Behavior: masks the value to the field width and preserves all other bits.
 */
uint32_t set_field(uint32_t word, int pos, int width, uint32_t value)
{
    if (pos < 0 || width <= 0 || pos >= 32 || width > 32 - pos) {
        return word;
    }

    uint32_t field_mask = width == 32 ? UINT32_MAX : (1u << width) - 1u;
    uint32_t mask = field_mask << pos;
    return (word & ~mask) | ((value & field_mask) << pos);
}
