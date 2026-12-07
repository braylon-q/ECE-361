#pragma once
#include <stdint.h>
#include <time.h>
#include "sensor.h"


typedef struct store store_t; //Opaque type

typedef enum {LEFT, RIGHT, ERROR} traverse_t;

typedef struct record {
    reading_t reading; //time_t timestamp, float temp, float rh
    int state;
    uint32_t status;
}record_t;

//functions: create, insert, find by key, in-order walk w callback, count, height, destroy

//Callback signature function for in-order walk
typedef void (*walk_cb)(record_t *record, void *user_data);

store_t *store_create(void);
void store_destroy(store_t *store);
int store_insert(store_t *store, record_t *record);
traverse_t record_compare(record_t *rec1, record_t *rec2);
record_t *store_find(store_t *store, time_t timestamp, int state); //state and timestamp are the key
void store_walk(store_t *store, walk_cb callback, void *user_data);
int store_count(store_t *store);
int store_height(store_t *store);





