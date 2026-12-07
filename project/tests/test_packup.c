#include <stdio.h>
#include <stdint.h>
#include "fsm.h"
#include "packup.h"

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
    uint32_t status = pack_status(WALK, 0xFu, 1);

    printf("Pack and unpack every status field\n");
    CHECK(get_field(status, 0, 3) == WALK);
    CHECK(get_field(status, 3, 1) == 1u); /* TRAFFIC_GREEN */
    CHECK(get_field(status, 4, 1) == 1u); /* TRAFFIC_YELLOW */
    CHECK(get_field(status, 5, 1) == 1u); /* TRAFFIC_RED */
    CHECK(get_field(status, 6, 1) == 1u); /* WALK */
    CHECK(get_field(status, 7, 1) == 1u); /* CROSSING_REQUESTED */

    printf("Unused status bits are zero\n");
    CHECK((status & ~0xFFu) == 0u);

    printf("\ntest_packup complete: %d total, %d passed, %d failed\n\n",
           passes + fails, passes, fails);
    return 0;
}
