#include <stdio.h>
#include <stdlib.h>
#include "report.h"
#include "store.h"
#include "sensor.h"

static int fails = 0;
static int passes = 0;

#define CHECK(cond) do{ \
    if (cond) { \
        printf("PASS: %s\n", #cond); \
        passes++; \
    } \
    else { \
        printf("FAIL: %s\n", #cond); \
        fails++; \
    } \
} while(0)

static int insert_record(store_t *store, time_t timestamp, int state, float temp, float rh)
{
    record_t *record = malloc(sizeof *record);
    if (record == NULL)
        return -1;

    record->reading.timestamp = timestamp;
    record->reading.temp = temp;
    record->reading.rh = rh;
    record->state = state;
    record->status = 0;

    if (store_insert(store, record) != 0) {
        free(record);
        return -1;
    }
    return 0;
}

int main(void) {
    /*
    Tests: an empty window; t0 after t1; a reading exactly at t0 and one exactly at t1; 
    a window before the first reading.
    */

    store_t *store = store_create();
    CHECK(store != NULL);

    printf("Empty window\n");
    int inserts_ok = 1;
    for (int i = 0; i < 100; i++) {
        if (insert_record(store, i + 1, i % 5, 20.0f + i, 50.0f + i) != 0)
            inserts_ok = 0;
    }
    CHECK(inserts_ok);
    CHECK(report_window(500, 510, store, stdout) == -1);

    printf("t0 after t1\n");
    CHECK(report_window(10, 5, store, stdout) == -1);

    printf("A reading exactly at t0 and one exactly at t1\n");
    CHECK(report_window(10, 11, store, stdout) == 0);

    printf("A window before the first reading\n");
    CHECK(report_window(0, 0, store, stdout) == -1);

    store_destroy(store);
    printf("\ntest_report complete: %d total, %d passed, %d failed\n\n", passes+fails, passes, fails);
    return 0;

}