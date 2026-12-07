#pragma once
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include "sensor.h"
#include "store.h"
#define MAX_LINES 1000

int report_window(time_t t0, time_t t1, store_t *store, FILE *output);
int report_format_time(time_t timestamp, char *buffer, size_t buffer_size);

typedef struct scenario {
    reading_t readings[MAX_LINES]; //array of readings in the scenario (time, temp, rh))
    uint32_t switches[MAX_LINES]; //switch states in the scenario
    int size; //number of entries in the scenario
} scenario_t;

