#include <stdio.h>
#include "fsm.h"
#include "store.h"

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

int main(void)
{
    record_t earlier = {.reading = {.timestamp = 100}, .state = GREEN};
    record_t later = {.reading = {.timestamp = 101}, .state = GREEN};
    record_t lower_state = {.reading = {.timestamp = 200}, .state = YELLOW};
    record_t higher_state = {.reading = {.timestamp = 200}, .state = RED};
    record_t equal = earlier;

    printf("Same state, different timestamps\n");
    CHECK(record_compare(&earlier, &later) == LEFT);
    CHECK(record_compare(&later, &earlier) == RIGHT);

    printf("Different states, same timestamp\n");
    CHECK(record_compare(&lower_state, &higher_state) == LEFT);
    CHECK(record_compare(&higher_state, &lower_state) == RIGHT);

    printf("Equal records\n");
    CHECK(record_compare(&earlier, &equal) == ERROR);

    printf("\ntest_record_compare complete: %d total, %d passed, %d failed\n\n",
           passes + fails, passes, fails);
    return 0;
}
