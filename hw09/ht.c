#include <stdio.h>
#include <stdlib.h>
#include "ht.h"

struct node {
    //Node structure as a linked list for each bucket in the hash table
    int key; size_t count; 
    struct node *next;
};

struct ht {
    size_t nbuckets; //Number of buckets in the hash table
    struct node **buckets; //Array of pointers to nodes (linked lists) (point->array->node)
};

ht_t *ht_create(size_t nbuckets) 
{
    /*
    Parameters: nbuckets - the number of buckets to create in the hash table
    Returns: a pointer to the newly created hash table (ht_t). NULL if nbuckets is 0 or 
    memory allocation fails. 


    Create a new hash table with nbuckets buckets, all empty, allocated on the heap. 
    */

    if (nbuckets == 0) 
        return NULL; // Return NULL if nbuckets is 0

    ht_t *t = malloc(sizeof *t); // Allocate memory for the hash table
    if (t == NULL) 
        return NULL; // Return NULL if memory allocation fails
    
    t->nbuckets = nbuckets; //set number of buckets
    t->buckets = calloc(nbuckets, sizeof *t->buckets); //allocate
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }
    return t;
}

void ht_destroy(ht_t *t)
{
    /*
    Parameters: t - pointer to hash table to destroy.
    returns nothing. 

    Free nodes and hash table itself. If t is NULL, do nothing.
    */
   if (t == NULL) 
        return; // Do nothing if t is NULL

    if (t-> buckets != NULL) {
        for (size_t i = 0; i < t->nbuckets; i++) {
            struct node *current = t->buckets[i]; //Head of linked list at bucket i
            while (current != NULL) { //NULL next will need to be initialized in ht_add
                struct node *temp = current; //create temp node to free.
                current = current->next;
                free(temp); // Free each node in the linked list
            }
        }
        free(t->buckets); // Free the array of buckets
    }
    free(t);
}

int ht_add(ht_t *t, int key)
{
    /*
    Parameters: t - pointer to hash table, key - integer key to add.
    Returns: 0 for success, -1 for any failure.

    Hash function: key %nbuckets. If the key already exists, increment its count.
    for a new key, create a new node at head of linked list for appropriate bucket, set count
    to 1 and next to NULL. Upon a failure, restore previous state of hash table.
    */
   if (t == NULL || t->buckets == NULL) 
        return -1; // Return -1 if t is NULL or buckets are NULL

    size_t unsigned_key = key < 0
        ? (size_t)-(key + 1) + 1
        : (size_t)key; //handle negative keys. convert to unsigned.
    size_t index = unsigned_key % t->nbuckets; // Calculate bucket index using hash function
    struct node *current = t->buckets[index]; // Get the head of the linked list at the bucket

    while (current != NULL) {
        if (current->key == key) { // If key already exists, increment count
            current->count++;
            return 0; // Success
        }
        current = current->next; // Move to the next node
    }

    // Key does not exist, create a new node
    struct node *new_node = malloc(sizeof *new_node);
    if (new_node == NULL) 
        return -1; // Return -1 if memory allocation fails

    new_node->key = key; // Set key
    new_node->count = 1; // Initialize count to 1
    new_node->next = t->buckets[index]; //Point new node's next to current head of linked list (NULL if empty)
    t->buckets[index] = new_node; // Inset new node as head of linked list.
    return 0; // Success
}

size_t ht_count(const ht_t *t, int key)
{
    /*
    Parameters: t - pointer to hash table, key - integer key to count.
    Returns: the number of times key was added, or 0 if it was never added or t is NULL.
    */
    if (t == NULL || t->buckets == NULL)
        return 0;

    size_t unsigned_key = key < 0
        ? (size_t)-(key + 1) + 1
        : (size_t)key;
    size_t index = unsigned_key % t->nbuckets;

    for (struct node *current = t->buckets[index]; current != NULL; current = current->next) {
        if (current->key == key)
            return current->count;
    }
    return 0;
}

size_t ht_size(const ht_t *t)
{
    /*
    Parameters: t - pointer to hash table.
    Returns: the number of different keys stored in the table.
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

size_t ht_longest_chain(const ht_t *t)
{
    /*
    Parameters: t - pointer to hash table.
    Returns: the number of nodes in the longest bucket chain, or 0 for an empty or NULL table.
    */
    if (t == NULL || t->buckets == NULL)
        return 0;

    size_t longest = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t length = 0;
        for (struct node *current = t->buckets[i]; current != NULL; current = current->next){
            length++;
        if (length > longest)
            longest = length;
        }
    }
    return longest;
}

