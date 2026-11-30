#include <stdio.h>
#include <stdlib.h>
#include "ht.h"

static int passes = 0;
static int fails = 0;

#define CHECK(cond) \
    do { \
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
    //TEST 1: create table with 0 buckets gives NULL
    CHECK(ht_create(0) == NULL);

    //TEST 2: One key added 3 times (count = 3, size = 1)
    ht_t *t = ht_create(10);
    CHECK(t != NULL);
    CHECK(ht_add(t, 5) == 0);
    CHECK(ht_add(t, 5) == 0);
    CHECK(ht_add(t, 5) == 0);
    CHECK(ht_count(t, 5) == 3);
    CHECK(ht_size(t) == 1);
    //TEST 3: Two keys added to same bucket
    CHECK(ht_add(t, 15) == 0);
    CHECK(ht_count(t, 15) == 1);
    CHECK(ht_size(t) == 2);
    
    //TEST 4: Key never added
    CHECK(ht_count(t, 25) == 0); 

    //TEST 5-10: setup tables
    printf("\nTable Tests...\n\n");
    ht_t *t_singleCount = ht_create(10);
    ht_t *t_1000_1000 = ht_create(1000);
    ht_t *t_10000_1000 = ht_create(1000);
    ht_t *t_10000_1009 = ht_create(1009);

    //Insert 1-1000 single step.
    for (int i = 1; i <= 1000; i++) {
        ht_add(t_singleCount, i);
        ht_add(t_1000_1000, i);
    }
    for (int i = 10; i <= 10000; i += 10) {
        ht_add(t_10000_1000, i);
        ht_add(t_10000_1009, i);
    }

    //TEST 5: 1-1000 counted once
    int single_count = 0;
    for (int i = 1; i <= 1000; i++) {
        single_count += ht_count(t_singleCount, i);
    }
    CHECK(single_count == 1000);

    //TEST 6: t_singleCount longest chain is 100
    CHECK(ht_longest_chain(t_singleCount) == 100);

    //TEST 7: t_1000_1000 longest chain is 1
    CHECK(ht_longest_chain(t_1000_1000) == 1);

    //TEST 8: t_10000_1000 longest chain is 10
    CHECK(ht_longest_chain(t_10000_1000) == 10);

    //TEST 9: t_10000_1009 longest chain is 1
    CHECK(ht_longest_chain(t_10000_1009) == 1);

    //TEST 10: NULL arguments return proper values
    CHECK(ht_count(NULL, 5) == 0);
    CHECK(ht_size(NULL) == 0);
    CHECK(ht_longest_chain(NULL) == 0);
    CHECK(ht_add(NULL, 5) == -1);

    //TEST 11: Destroying full tables
    ht_destroy(t_singleCount);
    ht_destroy(t_1000_1000);
    ht_destroy(t_10000_1000);
    ht_destroy(t_10000_1009);
    ht_destroy(t);
    
    printf("\n\n--SUMMARY--\n");
    printf("Passes: %d\n", passes);
    printf("Fails: %d\n", fails);
    printf("Total: %d\n", passes + fails);

    return fails != 0;
}
