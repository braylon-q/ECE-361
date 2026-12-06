#include <stdio.h>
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

int main(void) {
    /*
    Tests: an empty window; t0 after t1; a reading exactly at t0 and one exactly at t1; 
    a window before the first reading.
    */

    store_t *store = store_create();
    CHECK(store != NULL);

    printf("Empty window\n");
    for (int i = 0; i < 100; i++) {
        store_insert(store, &(record_t){.reading={.timestamp=i+1,.temp=20.0f+i,.rh=50.0f+i}, 
            .state=i%5, .status=0});
    }
    CHECK(report_window(500, 510, store, stdout) == -1);

    printf("t0 after t1\n");
    CHECK(report_window(10, 5, store, stdout) == -1);

    printf("A reading exactly at t0 and one exactly at t1\n");
    CHECK(report_window(10, 11, store, stdout) == 0);

    printf("A window before the first reading\n");
    CHECK(report_window(0, 0, store, stdout) == -1);

    printf("\n\ntest_store complete: %d total, %d passed, %d failed\n", passes+fails, passes, fails);
    return 0;

}