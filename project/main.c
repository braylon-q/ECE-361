#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aux.h"
#include "fsm.h"
#include "report.h"
#include "sensor.h"
#include "store.h"
#include "iom361_r4.h"

static uint32_t get_field(uint32_t word, int pos, int width);
static uint32_t set_field(uint32_t word, int pos, int width, uint32_t value);
static uint32_t panel_pressed(uint32_t now, uint32_t before);
static uint32_t timing_handler(float temp, state_t state);
static uint32_t state_leds(state_t state, uint32_t phase_tick);
static const char *state_name(state_t state);
static void state_color(state_t state, uint8_t *red, uint8_t *green, uint8_t *blue);
static uint32_t pack_status(state_t state, uint32_t leds, int crossing_requested);
static int scenario_load(FILE *input, scenario_t *scenario, time_t *start_time);
static int parse_time_arg(const char *text, time_t *value);

/*
 * Parameters: argc and argv from the command line.
 * Returns: 0 after a successful replay/report, or 1 if setup or processing fails.
 * Behavior: loads the scenario, advances the crossing controller once per second,
 * records each reading, and prints either a trace or the requested report.
 */
int main(int argc, char **argv)
{
    FILE *input = NULL;
    uint32_t *base = NULL;
    store_t *store = NULL;
    ht_t *state_totals = NULL;
    scenario_t scenario;
    time_t start_time = 0;
    time_t report_t0 = 0;
    time_t report_t1 = 0;
    int report_mode = 0;
    int exit_code = 1;
    int rc = 0;

    /* Accept either trace mode or the inclusive timestamp-window report mode. */
    if (argc == 2) {
        report_mode = 0;
    } else if (argc == 5 && strcmp(argv[2], "--report") == 0) {
        if (parse_time_arg(argv[3], &report_t0) != 0 ||
            parse_time_arg(argv[4], &report_t1) != 0) {
            fprintf(stderr, "Invalid report time window\n");
            return 1;
        }
        report_mode = 1;
    } else {
        fprintf(stderr, "Usage: %s scenario.txt [--report t0 t1]\n", argv[0]);
        return 1;
    }

    /* Load the scenario before initializing the modeled hardware. */
    input = fopen(argv[1], "r");
    if (input == NULL) {
        fprintf(stderr, "Failed to open scenario: %s\n", argv[1]);
        goto cleanup;
    }
    if (scenario_load(input, &scenario, &start_time) != 0) {
        fprintf(stderr, "Failed to load scenario: %s\n", argv[1]);
        goto cleanup;
    }
    if (fclose(input) != 0) {
        input = NULL;
        fprintf(stderr, "Failed to close scenario: %s\n", argv[1]);
        goto cleanup;
    }
    input = NULL;

    /* The board has one button switch and four ordered signal LEDs. */
    base = iom361_initialize(1, 4, &rc);
    if (base == NULL) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        goto cleanup;
    }
    iom361_set_display(false);

    store = store_create();
    state_totals = aux_createTable();
    if (store == NULL || state_totals == NULL) {
        fprintf(stderr, "Failed to allocate replay data structures\n");
        goto cleanup;
    }

    /* Start in GREEN and count the initial state entry. */
    state_t state = GREEN;
    time_t state_started = start_time;
    uint32_t phase_timeout = timing_handler(23.5f, state);
    uint32_t previous_switches = 0;
    uint32_t next_scenario_row = 0;
    uint32_t last_tick = (uint32_t)scenario.readings[scenario.size - 1].timestamp;
    int request_pending = 0;
    int crossing_requested = 0;

    if (aux_addState(state_totals, state) != 0) {
        fprintf(stderr, "Failed to update state-entry table\n");
        goto cleanup;
    }

    /* Each iteration is one second; scenario values hold until the next row. */
    for (uint64_t tick = 0; tick <= last_tick; tick++) {
        if (next_scenario_row < (uint32_t)scenario.size &&
            scenario.readings[next_scenario_row].timestamp == (time_t)tick) {
            _iom361_set_sensor1(scenario.readings[next_scenario_row].temp,
                                scenario.readings[next_scenario_row].rh);
            _iom361_set_switches(scenario.switches[next_scenario_row]);
            next_scenario_row++;
        }

        /* Read the current sensor and switch registers after applying any input row. */
        time_t now = start_time + (time_t)tick;
        float temp = 0.0f;
        float rh = 0.0f;
        if (sensor_read(base, &temp, &rh) != 0) {
            fprintf(stderr, "Sensor read failed at tick %" PRIu64 "\n", tick);
            goto cleanup;
        }

        uint32_t switches = iom361_readReg(base, SWITCHES_REG, &rc);
        if (rc != 0) {
            fprintf(stderr, "Switch read failed: %d\n", rc);
            goto cleanup;
        }

        /* Only a rising button edge in GREEN creates a pending crossing request. */
        uint32_t pressed = panel_pressed(switches, previous_switches) & 0x1u;
        if (state == GREEN && pressed != 0) {
            request_pending = 1;
            crossing_requested = 1;
        }

        uint32_t event_button = state == GREEN && request_pending ? 1u : 0u;
        event_t event = register_event(state_started, now, event_button, phase_timeout);
        state_t next_state = fsm_next(state, event);

        if (next_state != state) {
            state_t previous_state = state;
            state = next_state;
            state_started = now;
            phase_timeout = timing_handler(temp, state);

            if (previous_state == GREEN) {
                request_pending = 0;
                crossing_requested = 0;
            }
            if (aux_addState(state_totals, state) != 0) {
                fprintf(stderr, "Failed to update state-entry table\n");
                goto cleanup;
            }
        }

        /* Update state outputs, then pack the same signal values into the status word. */
        uint32_t phase_tick = (uint32_t)(now - state_started);
        uint32_t leds = state_leds(state, phase_tick);
        iom361_writeReg(base, LEDS_REG, leds, &rc);
        if (rc != 0) {
            fprintf(stderr, "LED write failed: %d\n", rc);
            goto cleanup;
        }

        uint8_t red;
        uint8_t green;
        uint8_t blue;
        state_color(state, &red, &green, &blue);
        iom361_writeReg(base, RGB_LED_REG, build_rgb_reg(1, red, green, blue), &rc);
        if (rc != 0) {
            fprintf(stderr, "RGB LED write failed: %d\n", rc);
            goto cleanup;
        }

        /* Store each post-transition reading under its state and absolute timestamp. */
        uint32_t status = pack_status(state, leds, crossing_requested);
        record_t *record = malloc(sizeof *record);
        if (record == NULL) {
            fprintf(stderr, "Failed to allocate reading record\n");
            goto cleanup;
        }
        record->reading.timestamp = now;
        record->reading.temp = temp;
        record->reading.rh = rh;
        record->state = state;
        record->status = status;

        if (store_insert(store, record) != 0) {
            free(record);
            fprintf(stderr, "Failed to store reading at tick %" PRIu64 "\n", tick);
            goto cleanup;
        }

        /* Report mode suppresses traces so stdout contains only report rows. */
        if (!report_mode) {
            struct tm *utc = gmtime(&now);
            char timestamp[32];
            const char *name = state_name((state_t)get_field(status, 0, 3));
            if (utc == NULL || name == NULL ||
                strftime(timestamp, sizeof timestamp, "%Y-%m-%d %H:%M:%S", utc) == 0) {
                fprintf(stderr, "Failed to format trace timestamp\n");
                goto cleanup;
            }
            if (printf("%s state=%s temp=%.1f rh=%.1f switches=0x%x "
                       "pressed=0x%x leds=0x%x status=0x%08x\n",
                       timestamp, name, temp, rh, switches, pressed, leds, status) < 0) {
                fprintf(stderr, "Failed to write trace output\n");
                goto cleanup;
            }
        }

        previous_switches = switches;
        if (tick == last_tick) {
            break;
        }
    }

    if (report_mode && report_window(report_t0, report_t1, store, stdout) != 0) {
        exit_code = 1;
    } else {
        exit_code = 0;
    }

cleanup:
    /* The store owns inserted records; destroy both per-run data structures. */
    if (input != NULL) {
        fclose(input);
    }
    store_destroy(store);
    aux_destroyHt(state_totals);
    return exit_code;
}

/*
 * Parameters: a 32-bit word and the bit position and width of a field.
 * Returns: the field shifted down to bit 0, or 0 for an invalid range.
 * Behavior: extracts the requested bit field without changing the source word.
 */
static uint32_t get_field(uint32_t word, int pos, int width)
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
static uint32_t set_field(uint32_t word, int pos, int width, uint32_t value)
{
    if (pos < 0 || width <= 0 || pos >= 32 || width > 32 - pos) {
        return word;
    }

    uint32_t field_mask = width == 32 ? UINT32_MAX : (1u << width) - 1u;
    uint32_t mask = field_mask << pos;
    return (word & ~mask) | ((value & field_mask) << pos);
}

/*
 * Parameters: current and previous switch-register values.
 * Returns: bits that changed from 0 to 1.
 * Behavior: identifies new presses without treating a held switch as repeated input.
 */
static uint32_t panel_pressed(uint32_t now, uint32_t before)
{
    return now & ~before;
}

/*
 * Parameters: rounded current temperature and the state being entered.
 * Returns: the state's duration in ticks, including the icy-road extension.
 * Behavior: selects a fixed timeout when the controller enters a state.
 */
static uint32_t timing_handler(float temp, state_t state)
{
    int icy = temp <= 3.0f;

    switch (state) {
        case GREEN: return 30;
        case YELLOW: return 4;
        case RED: return 2;
        case WALK: return icy ? 15 : 10;
        case FLASH_DONT_WALK: return icy ? 17 : 12;
        default: return 0;
    }
}

/*
 * Parameters: active state and elapsed ticks within that state.
 * Returns: the four-bit traffic/crosswalk LED mask.
 * Behavior: keeps traffic red during WALK and FLASH_DONT_WALK; the crosswalk
 * LED toggles each tick during FLASH_DONT_WALK.
 */
static uint32_t state_leds(state_t state, uint32_t phase_tick)
{
    switch (state) {
        case GREEN:
            return 1u << 0;
        case YELLOW:
            return 1u << 1;
        case RED:
            return 1u << 2;
        case WALK:
            return (1u << 2) | (1u << 3);
        case FLASH_DONT_WALK:
            return (1u << 2) | ((phase_tick % 2u == 0u) ? (1u << 3) : 0u);
        default:
            return 0;
    }
}

/*
 * Parameters: a crossing state.
 * Returns: its trace label, or "UNKNOWN" for an invalid enum value.
 * Behavior: maps internal state identifiers to stable output names.
 */
static const char *state_name(state_t state)
{
    switch (state) {
        case GREEN: return "GREEN";
        case YELLOW: return "YELLOW";
        case RED: return "RED";
        case WALK: return "WALK";
        case FLASH_DONT_WALK: return "FLASH_DONT_WALK";
        default: return "UNKNOWN";
    }
}

/*
 * Parameters: a state and pointers to red, green, and blue duty-cycle outputs.
 * Returns: nothing.
 * Behavior: fills the RGB duty cycles assigned to the state.
 */
static void state_color(state_t state, uint8_t *red, uint8_t *green, uint8_t *blue)
{
    switch (state) {
        case GREEN:
            *red = 0; *green = 255; *blue = 0;
            break;
        case YELLOW:
            *red = 255; *green = 255; *blue = 0;
            break;
        case RED:
            *red = 255; *green = 0; *blue = 0;
            break;
        case WALK:
            *red = 255; *green = 255; *blue = 255;
            break;
        case FLASH_DONT_WALK:
            *red = 255; *green = 165; *blue = 0;
            break;
        default:
            *red = 0; *green = 0; *blue = 0;
            break;
    }
}

/*
 * Parameters: current state, LED mask, and whether a crossing is requested.
 * Returns: status word with the specified state, signal, and request fields set.
 * Behavior: packs only bits 0 through 7, leaving all unused bits clear.
 */
static uint32_t pack_status(state_t state, uint32_t leds, int crossing_requested)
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
 * Parameters: scenario input stream and output pointers for rows and start time.
 * Returns: 0 on success, or -1 for malformed, empty, or unreadable input.
 * Behavior: parses the start epoch and strictly increasing tick/temp/RH/switch rows.
 */
static int scenario_load(FILE *input, scenario_t *scenario, time_t *start_time)
{
    if (input == NULL || scenario == NULL || start_time == NULL) {
        return -1;
    }

    char line[256];
    int seen_start = 0;
    uint32_t previous_tick = 0;
    scenario->size = 0;

    while (fgets(line, sizeof line, input) != NULL) {
        char *cursor = line;
        while (isspace((unsigned char)*cursor)) {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '#') {
            continue;
        }

        if (!seen_start) {
            char keyword[32];
            long long epoch;
            if (sscanf(cursor, "%31s %lld", keyword, &epoch) != 2 ||
                strcmp(keyword, "start") != 0) {
                return -1;
            }
            *start_time = (time_t)epoch;
            if ((long long)*start_time != epoch) {
                return -1;
            }
            seen_start = 1;
            continue;
        }

        unsigned long long parsed_tick;
        float temp;
        float rh;
        unsigned long parsed_switches;
        if (sscanf(cursor, "%llu %f %f %lx",
                   &parsed_tick, &temp, &rh, &parsed_switches) != 4 ||
            parsed_tick > UINT32_MAX ||
            parsed_switches > UINT32_MAX ||
            scenario->size >= MAX_LINES) {
            return -1;
        }

        uint32_t tick = (uint32_t)parsed_tick;
        if (scenario->size > 0 && tick <= previous_tick) {
            return -1;
        }

        reading_t *reading = &scenario->readings[scenario->size];
        reading->timestamp = (time_t)tick;
        reading->temp = temp;
        reading->rh = rh;
        scenario->switches[scenario->size] = (uint32_t)parsed_switches;
        scenario->size++;
        previous_tick = tick;
    }

    return seen_start && scenario->size > 0 && !ferror(input) ? 0 : -1;
}

/*
 * Parameters: decimal timestamp text and an output pointer for time_t.
 * Returns: 0 on successful conversion, or -1 for invalid/out-of-range input.
 * Behavior: parses one complete signed integer timestamp.
 */
static int parse_time_arg(const char *text, time_t *value)
{
    if (text == NULL || value == NULL) {
        return -1;
    }

    errno = 0;
    char *end = NULL;
    long long parsed = strtoll(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0') {
        return -1;
    }

    time_t converted = (time_t)parsed;
    if ((long long)converted != parsed) {
        return -1;
    }
    *value = converted;
    return 0;
}
