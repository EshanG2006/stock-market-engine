/*
 * ================================================================
 *  hashmap.c  —  Hash Map with Separate Chaining
 *
 *  WHY HASH MAP?
 *  ─────────────
 *  Order cancellation and search need O(1) lookup by ID.
 *  Searching a heap for a specific ID is O(n) — too slow.
 *  A hash map gives O(1) average case for insert/search/delete.
 *
 *  DESIGN
 *  ──────
 *  Hash Function : order_id % HASH_SIZE
 *  Collision     : Separate chaining (linked list per bucket)
 *  Load Factor   : With HASH_SIZE=2048 and typical order counts
 *                  under 1000 the load factor stays below 0.5
 *                  giving excellent average performance.
 *
 *  COMPLEXITY
 *  ──────────
 *  Insert : O(1) average
 *  Search : O(1) average  — O(n) worst case (all same bucket)
 *  Delete : O(1) average
 *
 *  WHY SEPARATE CHAINING OVER OPEN ADDRESSING?
 *  ─────────────────────────────────────────────
 *  Orders are frequently inserted and deleted. Open addressing
 *  degrades with deletions due to tombstone markers.
 *  Separate chaining handles deletions cleanly.
 * ================================================================
 */

#include "../include/stock.h"

/* ── Hash function  O(1) ────────────────────────────────────── */
static int hash(int order_id)
{
    return abs(order_id) % HASH_SIZE;
}

/* ── Initialise all buckets to NULL ─────────────────────────── */
void hmap_init(HashMap *m)
{
    memset(m->buckets, 0, sizeof(m->buckets));
    m->count = 0;
}

/* ── Insert order  O(1) average ─────────────────────────────── */
void hmap_insert(HashMap *m, Order o)
{
    int idx = hash(o.order_id);

    /* Check if order_id already exists — update if so */
    HashEntry *curr = m->buckets[idx];
    while (curr) {
        if (curr->order_id == o.order_id) {
            curr->order = o;   /* update existing */
            return;
        }
        curr = curr->next;
    }

    /* New entry — insert at head of chain */
    HashEntry *entry = malloc(sizeof(HashEntry));
    if (!entry) {
        fprintf(stderr, C_RED "[ERROR] HashMap alloc failed.\n" C_RESET);
        return;
    }
    entry->order_id = o.order_id;
    entry->order    = o;
    entry->next     = m->buckets[idx];
    m->buckets[idx] = entry;
    m->count++;
}

/* ── Search by order ID  O(1) average ───────────────────────── */
Order *hmap_search(HashMap *m, int order_id)
{
    int idx = hash(order_id);
    HashEntry *curr = m->buckets[idx];
    while (curr) {
        if (curr->order_id == order_id)
            return &curr->order;
        curr = curr->next;
    }
    return NULL;  /* not found */
}

/* ── Update order in map  O(1) average ──────────────────────── */
void hmap_update(HashMap *m, Order o)
{
    int idx = hash(o.order_id);
    HashEntry *curr = m->buckets[idx];
    while (curr) {
        if (curr->order_id == o.order_id) {
            curr->order = o;
            return;
        }
        curr = curr->next;
    }
}

/* ── Delete by order ID  O(1) average ───────────────────────── */
int hmap_delete(HashMap *m, int order_id)
{
    int idx = hash(order_id);
    HashEntry *curr = m->buckets[idx];
    HashEntry *prev = NULL;

    while (curr) {
        if (curr->order_id == order_id) {
            if (prev) prev->next       = curr->next;
            else       m->buckets[idx] = curr->next;
            free(curr);
            m->count--;
            return 1;  /* success */
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;  /* not found */
}

/* ── Free all entries  O(n) ─────────────────────────────────── */
void hmap_free(HashMap *m)
{
    for (int i = 0; i < HASH_SIZE; i++) {
        HashEntry *curr = m->buckets[i];
        while (curr) {
            HashEntry *tmp = curr->next;
            free(curr);
            curr = tmp;
        }
        m->buckets[i] = NULL;
    }
    m->count = 0;
}