#include <stdio.h>
#include "aux.h"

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
    Tests: look up a state that was never inserted; two states in the same bucket; 
    update an existing entry; destroy a table whose buckets have chains. 
    */
    
    ht_t *ht = aux_createTable();
    CHECK(ht != NULL);

    printf("Look up a state that was never inserted\n");
    CHECK(aux_findState(ht, 0) == 0);

    printf("Insert two states in the same bucket\n");
    aux_addState(ht, 0);
    aux_addState(ht, 3);
    CHECK(aux_findState(ht, 0) == 1);
    CHECK(aux_findState(ht, 3) == 1); 

    printf("Update and existing entry\n");
    CHECK(aux_addState(ht, 0) == 0 && aux_findstate(ht, 0) == 2);

    printf("Destroy a table whose buckets have chains\n");
    aux_destroyHt(ht);
    CHECK(0 == 0); //dummy check to ensure we reach this point

    printf("\n\ntest_aux complete: %d total, %d passed, %d failed\n", passes+fails, passes, fails);
    return 0;
}