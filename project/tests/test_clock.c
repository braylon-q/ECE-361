#include <stdio.h>
#include <string.h>
#include <time.h>
#include "report.h"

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

static int time_matches(time_t timestamp, const char *expected)
{
    char formatted[32];
    return report_format_time(timestamp, formatted, sizeof formatted) == 0 &&
           strcmp(formatted, expected) == 0;
}

int main(void)
{
    const time_t scenario_start = (time_t)1791273600;

    printf("Scenario start time prints as given\n");
    CHECK(time_matches(scenario_start, "2026-10-06 08:00:00"));

    printf("59 seconds after the start time\n");
    CHECK(time_matches(scenario_start + 59, "2026-10-06 08:00:59"));

    printf("One second after 23:59:59 crosses to the next date\n");
    CHECK(time_matches((time_t)1791331199, "2026-10-06 23:59:59"));
    CHECK(time_matches((time_t)1791331200, "2026-10-07 00:00:00"));

    printf("2027-02-28 advances to 2027-03-01\n");
    CHECK(time_matches((time_t)1803772800, "2027-02-28 00:00:00"));
    CHECK(time_matches((time_t)1803859200, "2027-03-01 00:00:00"));

    printf("\ntest_clock complete: %d total, %d passed, %d failed\n\n",
           passes + fails, passes, fails);
    return 0;
}
