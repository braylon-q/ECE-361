#include <stdio.h>
#include "iom361_r4.h"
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

int main(void)
{
    int rc = 0;
    uint32_t *base = iom361_initialize(1, 4, &rc);
    reading_t reading = {0};

    CHECK(base != NULL && rc == 0);
    if (base == NULL) {
        printf("\n\ntest_sensor complete: %d total, %d passed, %d failed\n",
               passes + fails, passes, fails);
        return 0;
    }

    iom361_set_display(false);

    printf("Sensor conversion at 0 C\n");
    _iom361_set_sensor1(0.0f, 50.0f);
    CHECK(sensor_read(base, &reading) == 0);
    CHECK(reading.temp == 0.0f);
    CHECK(reading.rh == 50.0f);

    printf("Sensor conversion at 100 C\n");
    _iom361_set_sensor1(100.0f, 50.0f);
    CHECK(sensor_read(base, &reading) == 0);
    CHECK(reading.temp == 100.0f);
    CHECK(reading.rh == 50.0f);

    printf("Sensor conversion at the 3 C icy-road threshold\n");
    _iom361_set_sensor1(3.0f, 50.0f);
    CHECK(sensor_read(base, &reading) == 0);
    CHECK(reading.temp == 3.0f);
    CHECK(reading.rh == 50.0f);

    printf("\ntest_sensor complete: %d total, %d passed, %d failed\n\n",
           passes + fails, passes, fails);
    return 0;
}
