#pragma once
#include <time.h>
#include <stdint.h>

typedef struct reading {
    time_t timestamp;
    float temp; //temperature in celsius
    float rh; //relative humidity in percent
} reading_t;


int sensor_read(uint32_t *base, reading_t *fill);
/*
Reads TEMP_REG and HUMID_REG from the IOM361 device and converts the values to
Celsius and relative humidity percent, rounded to one decimal place. Returns 0 on success and -1 on failure.
Stores the converted values in the locations pointed to by temp_c and rh_pct.
*/