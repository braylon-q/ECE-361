#include <stdint.h>
#include <stdlib.h>
#include "aux.h"

struct node {
    int key;
    size_t count;
    size_t ticks;
    struct node *next;
};

struct ht {
    size_t nbuckets; 
    struct node **buckets;
}; //ht_t

ht_t *aux_createTable(void) {
    /*
    Returns a pointer to a structure ht_t. NULL if no space available.
    Table allocated on the heap.
    */
    ht_t *t = malloc(sizeof *t);
    if (t == NULL) return NULL;

    t->nbuckets = 3; //per spec
    t->buckets = calloc(t->nbuckets, sizeof *t->buckets);
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    return t;
}

int aux_addState(ht_t *t, int state)
{
    /*
    Parameters: A pointer to hash table t, integer state.
    Returns: 0 on success, -1 on failure.

    Hash function: state %nbuckets (KEPT, see SPEC.md). If the state already exists, increment its count.
    for a new state, create a new node at head of linked list for appropriate bucket, set count
    to 1 and next to NULL. Upon a failure, restore previous state of hash table.
    */
   if (t == NULL || t->buckets == NULL) 
        return -1; // Return -1 if t is NULL or buckets are NULL

    size_t unsigned_state = state < 0
        ? (size_t)-(state + 1) + 1
        : (size_t)state; //handle negative keys. convert to unsigned.
    size_t index = unsigned_state % t->nbuckets; // Calculate bucket index using hash function
    struct node *current = t->buckets[index]; // Get the head of the linked list at the bucket

    while (current != NULL) {
        if (current->key == state) { // If key already exists, increment count
            if (current->count == SIZE_MAX)
                return -1;
            current->count++;
            return 0; // Success
        }
        current = current->next; // Move to the next node
    }

    // Key does not exist, create a new node
    struct node *new_node = malloc(sizeof *new_node);
    if (new_node == NULL) 
        return -1; // Return -1 if memory allocation fails

    new_node->key = state; // Set key as current state
    new_node->count = 1; // Initialize count to 1
    new_node->ticks = 0; // No duration has been accumulated yet
    new_node->next = t->buckets[index]; //Point new node's next to current head of linked list (NULL if empty)
    t->buckets[index] = new_node; // Inset new node as head of linked list.
    return 0; // Success
}

int aux_addStateTicks(ht_t *t, int state, size_t ticks)
{
    if (t == NULL || t->buckets == NULL || t->nbuckets == 0)
        return -1;

    size_t unsigned_state = state < 0
        ? (size_t)-(state + 1) + 1
        : (size_t)state;
    size_t index = unsigned_state % t->nbuckets;

    for (struct node *current = t->buckets[index]; current != NULL; current = current->next) {
        if (current->key == state) {
            if (SIZE_MAX - current->ticks < ticks)
                return -1;
            current->ticks += ticks;
            return 0;
        }
    }

    return -1;
}

int aux_findState(ht_t *t, int state)
{
    /*
    Parameters: pointer to hash table t, integer state
    Returns: count of state (# times visited, 0 if not)
    */

    if (t == NULL || t->buckets == NULL)
        return 0;

    size_t unsigned_state = state < 0
        ? (size_t)-(state + 1) + 1
        : (size_t)state; //Unsigned conversion; shouldn't be needed, but here anyway
                
    size_t index = unsigned_state % t->nbuckets;

    for (struct node *current = t->buckets[index]; current != NULL; current = current->next) {
        if (current->key == state)
            return current->count;
    }
    return 0;
}
int aux_size(ht_t *t)
{
    /*
    Parameters: pointer to hash table t
    Returns: size (# nodes) in hash table

    Visits every node in hash table and increments size for each
    node pointed to by hash table array. Returns 0 if empty or t is NULL/
    t->buckets is NULL.
    */
    if (t == NULL || t->buckets == NULL)
        return 0;

    size_t size = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        for (struct node *current = t->buckets[i]; current != NULL; current = current->next)
            size++;
    }
    return size;
}

void aux_visit(ht_t *t, aux_visit_cb callback, void *user_data)
{
    if (t == NULL || t->buckets == NULL || callback == NULL)
        return;

    for (size_t i = 0; i < t->nbuckets; i++) {
        for (struct node *current = t->buckets[i]; current != NULL; current = current->next)
            callback(current->key, current->count, current->ticks, user_data);
    }
}

void aux_destroyHt(ht_t *t)
{
    /*
    Parameters: t - pointer to hash table to destroy.
    returns nothing. 

    Free nodes and hash table itself. If t is NULL, do nothing.
    */
   if (t == NULL) return; //return for bad input

   if (t->buckets != NULL) {
        for (size_t i = 0; i < t->nbuckets; i++) {
            struct node *head = t->buckets[i]; //create temp head container at bucket i
            while (head != NULL) {
                t->buckets[i] = head->next; //move head to next in linked list
                free(head); //free current head
                head = t->buckets[i]; //traverse forward
            }
        }
        free(t->buckets); //free buckets array
   }
   free(t); //free hash table
}