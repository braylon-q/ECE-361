#include "report.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include "fsm.h"
#include "store.h"

/* Holds the selected records and bounds while the store walk collects matches. */
typedef struct {
    record_t **records;
    size_t count;
    size_t capacity;
    time_t t0;
    time_t t1;
    int failed;
} report_context_t;

/*
 * Parameters: a record from the store walk and report_context_t via user_data.
 * Returns: nothing.
 * Behavior: keeps records whose timestamps fall within the inclusive window.
 * Marks the context failed if the preallocated result array is unexpectedly full.
 */
static void collect_window_record(record_t *record, void *user_data)
{
    report_context_t *context = user_data;

    if (record == NULL || record->reading.timestamp < context->t0 ||
        record->reading.timestamp > context->t1) {
        return;
    }

    if (context->count >= context->capacity) {
        context->failed = 1;
        return;
    }

    context->records[context->count++] = record;
}

/*
 * Parameters: two record pointers supplied by qsort.
 * Returns: negative, zero, or positive according to timestamp order.
 * Behavior: sorts chronologically, using state as a deterministic tie-breaker.
 */
static int compare_timestamp(const void *left, const void *right)
{
    const record_t *a = *(record_t * const *)left;
    const record_t *b = *(record_t * const *)right;

    if (a->reading.timestamp < b->reading.timestamp) return -1;
    if (a->reading.timestamp > b->reading.timestamp) return 1;
    if (a->state < b->state) return -1;
    if (a->state > b->state) return 1;
    return 0;
}

/*
 * Parameters: the integer state stored in a record.
 * Returns: the printable state name, or NULL for an unknown state.
 * Behavior: maps FSM state values to their report labels.
 */
static const char *state_name(int state)
{
    switch (state) {
        case GREEN: return "GREEN";
        case YELLOW: return "YELLOW";
        case RED: return "RED";
        case WALK: return "WALK";
        case FLASH_DONT_WALK: return "FLASH_DONT_WALK";
        default: return NULL;
    }
}

/*
 * Parameters: Unix timestamp, output buffer, and its capacity.
 * Returns: 0 on success, or -1 if conversion/formatting fails.
 * Behavior: formats the timestamp as UTC using YYYY-MM-DD HH:MM:SS.
 */
int report_format_time(time_t timestamp, char *buffer, size_t buffer_size)
{
    if (buffer == NULL || buffer_size == 0) {
        return -1;
    }

    struct tm *utc = gmtime(&timestamp);
    if (utc == NULL || strftime(buffer, buffer_size, "%Y-%m-%d %H:%M:%S", utc) == 0) {
        return -1;
    }

    return 0;
}

int report_window(time_t t0, time_t t1, store_t *store, FILE *output)
{
    /*
     * Parameters: inclusive timestamp bounds, store to read, and output stream.
     * Returns: 0 when records are printed, or -1 on failure/no matching records.
     * Behavior: walks the store through its public API, prints matching readings
     * in timestamp order, and reports when the window contains no readings.
     * 
     * 
    Print all records in the store that fall within timestamps t0-t1 inclusive
    to given output file with this format:
    <timestamp> <state> <temp> <rh> 

    If no readings are within the time window, report a message saying so.

    Read records using store.h functions only.
    */
    if (output == NULL) {
        return -1;
    }

    if (t0 > t1 || store == NULL) {
        fputs("Invalid time window.\n", output);
        return -1;
    }

    /* Size the result array from the store, then collect only window matches. */
    int node_count = store_count(store);
    if (node_count <= 0) {
        fputs("No nodes to read from.\n", output);
        return -1;
    }

    record_t **matches = calloc((size_t)node_count, sizeof *matches);
    if (matches == NULL) {
        return -1;
    }

    report_context_t context = {
        .records = matches,
        .capacity = (size_t)node_count,
        .t0 = t0,
        .t1 = t1
    };
    store_walk(store, collect_window_record, &context);

    if (context.failed || context.count == 0) {
        free(matches);
        if (context.count == 0) {
            fputs("No readings in time window.\n", output);
        }
        return -1; 
    }

    /* Store order is state-first, so sort matches by time before printing. */
    qsort(matches, context.count, sizeof *matches, compare_timestamp);

    /* Format timestamps as UTC and print the fields required by the report. */
    for (size_t i = 0; i < context.count; i++) {
        record_t *record = matches[i];
        const char *name = state_name(record->state);
        char timestamp[32];

        if (name == NULL ||
            report_format_time(record->reading.timestamp, timestamp, sizeof timestamp) != 0 ||
            fprintf(output, "%s state=%s temp=%.1f rh=%.1f\n",
                    timestamp, name, record->reading.temp, record->reading.rh) < 0) {
            free(matches);
            return -1;
        }
    }

    free(matches);
    return 0;
}