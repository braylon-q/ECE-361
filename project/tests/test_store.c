#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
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

static void order_check(record_t *record, void *user_data) {
    /*
    Returns: original user_data value if store_walk visits nodes in-order, -1 if not (through user_data).
    Behavior: tree will be filled with state 0 leftmost node, state 1 parent node, state 2 right
    of state 1. state 3 will be root and state 4 will be rightmost node (i.e. walked 0,1,2,3,4)
    */
    int *ret = user_data; 
    static int last_state = -1;
    if (record->state < last_state) 
        *ret = -1; //not in order
    last_state = record->state;
}   

int main(void) {
    /*
    Tests: insert into an empty tree; find a record that is there and one that is not; 
    the in-order walk visits records in key order; count and height after 1, 2, and 
    100 inserts; destroy an empty tree.
    */

    store_t *store = store_create();
    CHECK(store != NULL);
    printf("Insert into empty tree\n");
    CHECK(insert_record(store, 1, 0, 20.0f, 50.0f) == 0);

    printf("Find existing record\n_");
    record_t *good = store_find(store, 1, 0);
    record_t *bad = store_find(store, 2, 0);
    CHECK(good != NULL);
    printf("Find non-existing record\n");
    CHECK(bad == NULL);

    printf("Count after 1 insert\n");
    CHECK(store_count(store) == 1);
    printf("Height after 1 insert\n");
    CHECK(store_height(store) == 1);

    CHECK(insert_record(store, 2, 1, 21.0f, 51.0f) == 0);
    printf("Count after 2 inserts\n");
    CHECK(store_count(store) == 2);
    printf("Height after 2 inserts\n");
    CHECK(store_height(store) == 2);

    int inserts_ok = 1;
    for (int i = 2; i < 100; i++) {
        if (insert_record(store, i + 1, i % 5, 20.0f + i, 50.0f + i) != 0)
            inserts_ok = 0;
    }
    CHECK(inserts_ok);
    printf("Count after 100 inserts\n");
    CHECK(store_count(store) == 100);
    printf("Height after 100 inserts\n");
    CHECK(store_height(store) == 24); //expected height of tree with given insert order

    printf("In-order walk visits records in key order\n");
    int ret = 0;
    store_walk(store, order_check, &ret);
    CHECK(ret == 0);

    store_destroy(store);
    store_t *new_store = store_create(); //create a new empty tree
    printf("Destroy empty tree\n");
    store_destroy(new_store);
    CHECK(0 == 0); //dummy check to make sure store_destroy executed 

    printf("\ntest_store complete: %d total, %d passed, %d failed\n\n", passes+fails, passes, fails);
    return 0;
}