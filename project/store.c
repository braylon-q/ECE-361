#include <stdio.h>
#include <stdlib.h>
#include "store.h"

struct store {
    record_t *key; //record_t pointer to key at current node
    struct store *left; //left child node
    struct store *right; //right child node
}; //store_t

typedef void (*walk_cb)(record_t *record, void *user_data); 
//FIXME: Callback functions will need to be declared in the .h file so main can make use of them
//This will need to be done in the future.

store_t *store_create(void)
{
    /*
    Parameters: none
    Return: pointer to a new store_t object, or NULL on failure

    Initializes new store_t using calloc (fill with NULL) using sizeof store_t. 
    */
    store_t *new_store = (store_t *)calloc(1, sizeof *new_store);
    if (new_store == NULL)
        return NULL; //calloc failed

    return new_store;
}

void store_destroy(store_t *store)
{
    /*
    Parameters: pointer to store_t object to-be-destroyed
    Return: none

    free all memory assosicated with store_t object, using post-order visit (root node free'd last).
    recursively free left->right->upward to root node. Does nothing if store is NULL.
    */
    if (store == NULL)
        return; //nothing to free

    store_destroy(store->left); //walk left as far as possible first
    store_destroy(store->right); //then walk right as far as possible
    free(store->key); //free data at current node
    free(store); //free current node after data (record_t key) has been freed
}

int store_insert(store_t *store, record_t *record)
{
    /*
    Parameters: pointer to store_t object, pointer to record_t object to insert
    Return: 0 on success, -1 on failure

    Inserts record_t object into store_t object. First sorts by state, then by timestamp.
    If state >= state of current node, walk right. If state < current node, walk left. 
    Then, sort by timestamp (only will change things for equal states). Greater timestamps go right
    , lesser ones go left. If timestamp is equal, something has gone wrong. Keep store the same
    and return -1. If store is NULL, return -1. If record is NULL, return -1.
    */
    int rtn_code = 0; //initialize return code to 0

    if (store == NULL || record == NULL)
        return -1; //invalid inputs
    
    if (store->key == NULL) {
        store->key = record; //insert record at base node
        return 0;
    }
    else if (record->state > store->key->state) {
        //walk right
        if (store->right == NULL) {
            store->right = store_create(); //create new node at right child
            if (store->right != NULL) {
                store->right->key = record; //insert record at right child
                return 0;
            }
            else {
                return -1; //calloc failed
            }
        }
        rtn_code = store_insert(store->right, record); //walk right
    }
    else if (record->state < store->key->state) {
        //walk left
        if (store->left == NULL) {
            store->left = store_create(); //create new node at left child
            if (store->left != NULL) {
                store->left->key = record; //insert record at left child
                return 0;
            }
            else {
                return -1; //calloc failed
            }
        }
        rtn_code = store_insert(store->left, record); //walk left
    }
   //states are equal, sort by timestamp
    else if (record->reading.timestamp > store->key->reading.timestamp) {
        //walk right
        if (store->right == NULL) {
            store->right = store_create(); //create new node at right child
            if (store->right != NULL) {
                store->right->key = record; //insert record at right child
                return 0;
            }
            else {
                return -1; //calloc failed
            }
        }
        rtn_code = store_insert(store->right, record); //walk right
    }
    else if (record->reading.timestamp < store->key->reading.timestamp) {
        //walk left
        if (store->left == NULL) {
            store->left = store_create(); //create new node at left child
            if (store->left != NULL) {
                store->left->key = record; //insert record at left child
                return 0;
            }
            else {
                return -1; //calloc failed
            }
        }
        rtn_code = store_insert(store->left, record); //walk left
    }
    else { //timestamps are equal, something has gone wrong. Keep tree the same and return -1.
        return -1;
    }

    return rtn_code; //return 0 if successful, -1 if failed
}


record_t *store_find(store_t *store, time_t timestamp, int state)
{
    /*
    Parameters: pointer to store_t object, timestamp and state to search for
    Return: pointer to record_t object if found, NULL if not found or store is NULL.

    Search for record_t object in store_t using state as primary key and timestamp as secondary key.
    if state > current node state, walk right. If state < current node state, walk left. If states are equal,
    compare timestamps. If timestamp > current node timestamp, walk right. If timestamp < current node 
    timestamp, walk left. If both state and timestamp are equal, return pointer to record_t object at current node.
    */
    if (store == NULL || store->key == NULL) return NULL; //store is empty or NULL

    if (state > store->key->state) {
        return store_find(store->right, timestamp, state); //walk right
    }
    else if (state < store->key->state) {
        return store_find(store->left, timestamp, state); //walk left
    }
    //states are equal, compare timestamps
    else if (timestamp > store->key->reading.timestamp) {
        return store_find(store->right, timestamp, state); //walk right
    }
    else if (timestamp < store->key->reading.timestamp) {
        return store_find(store->left, timestamp, state); //walk left
    }
    else { //both state and timestamp are equal, return pointer to record_t object at current node
        return store->key;
    }

}

void store_walk(store_t *store, walk_cb callback, void *user_data)
{
    /*
    Parameters: pointer to store_t store, callback function pointer (see header file),
    and a pointer to user_data, which is used to give a return to the caller of store_walk.
    Returns: none, but user_data can return information.

    Walk store_t recursively in-order (left->root->right) and call callback function on 
    each node. If store is NULL, do nothing. If callback is NULL, do nothing. User data may be NULL.
    */
    if (store == NULL || callback == NULL) 
        return; //Nothing to walk or no reason to walk.

    store_walk(store->left, callback, user_data); //walk left
    callback(store->key, user_data); //call callback function on current node
    store_walk(store->right, callback, user_data); //walk right
}

int store_count(store_t *store)
{
    /*
    Pareters: pointer to store_t object
    Return: # nodes in store_t object, or 0 if store is NULL.

    Count nodes in store_t recursively using post-order traversal (left->right->root).
    */
    if (store == NULL) 
        return 0; //store is NULL, return 0

    return 1 + store_count(store->left) + store_count(store->right); //count current node + left + right
}

int store_height(store_t *store)
{
    /*
    Parameters: pointer to store_t object
    return: height of store_t object, or 0 if store is NULL.

    Recursively find the height of the left and right subtrees, returning the greater
    of the two plus 1 for the current node.
    */

    if (store == NULL) 
        return 0; //return 0 if store is NULL
    else if (store->left == NULL && store->right == NULL) 
        return 1; //return 1 if store is a leaf node (no children)

    size_t leftHeight = 0; //initialize left height to 0
    size_t rightHeight = 0; //initialize right height to 0

    /*These calls will eventually collapse to 0. The leaf where left & right = NULL
    returns 0 for both, then node will return 1, next node returns 2, etc. until we reach 
    the root node, which will return the total height of the tree.
    */
    if (store->left != NULL)
        leftHeight = store_height(store->left); //get height of left subtree
    if (store->right != NULL)
        rightHeight = store_height(store->right); //get height of right subtree

    return (leftHeight > rightHeight ? leftHeight : rightHeight) + 1; //return greater height plus 1 for current node
}
