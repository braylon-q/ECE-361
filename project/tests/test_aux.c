#include <stdio.h>
#include "aux.h"

static int fails = 0;
static int passes = 0;

typedef struct {
    int visited;
    size_t state0_count;
    size_t state0_ticks;
    size_t state3_count;
    size_t state3_ticks;
} visit_results_t;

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

static void check_visited_state(int state, size_t count, size_t ticks, void *user_data)
{
    visit_results_t *results = user_data;
    results->visited++;

    if (state == 0) {
        results->state0_count = count;
        results->state0_ticks = ticks;
    } else if (state == 3) {
        results->state3_count = count;
        results->state3_ticks = ticks;
    }
}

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
    CHECK(aux_addState(ht, 0) == 0 && aux_findState(ht, 0) == 2);

    printf("Accumulate ticks across visits to each state\n");
    CHECK(aux_addStateTicks(ht, 0, 5) == 0);
    CHECK(aux_addStateTicks(ht, 0, 7) == 0);
    CHECK(aux_addStateTicks(ht, 3, 11) == 0);
    CHECK(aux_addStateTicks(ht, 9, 1) == -1);

    printf("Visit every state entry, including chained buckets\n");
    visit_results_t results = {0};
    aux_visit(ht, check_visited_state, &results);
    CHECK(results.visited == 2);
    CHECK(results.state0_count == 2 && results.state0_ticks == 12);
    CHECK(results.state3_count == 1 && results.state3_ticks == 11);

    printf("Destroy a table whose buckets have chains\n");
    aux_destroyHt(ht);
    CHECK(0 == 0); //dummy check to ensure we reach this point

    printf("\ntest_aux complete: %d total, %d passed, %d failed\n\n", passes+fails, passes, fails);
    return 0;
}