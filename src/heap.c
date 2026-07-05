/*
 * ================================================================
 *  heap.c  —  Max Heap (Buy Orders) + Min Heap (Sell Orders)
 *
 *  WHY TWO HEAPS?
 *  ──────────────
 *  Buy  orders → Max Heap: highest bidder gets matched first
 *  Sell orders → Min Heap: cheapest seller gets matched first
 *
 *  Same struct, same functions — only comparison flips.
 *  is_max_heap = 1 → parent must be GREATER than children
 *  is_max_heap = 0 → parent must be LESS    than children
 *
 *  PRIORITY RULES (Price-Time Priority)
 *  ──────────────────────────────────────
 *  Primary  sort: price (high for buy, low for sell)
 *  Secondary sort: timestamp (older order wins tie)
 *
 *  This is exactly how NSE/BSE matching works.
 *
 *  COMPLEXITY
 *  ───────────
 *  push (insert + sift up)   : O(log n)
 *  pop  (remove + sift down) : O(log n)
 *  peek (read top)           : O(1)
 *  remove by ID (lazy mark)  : O(n) scan + O(log n) fix
 * ================================================================
 */

#include "../include/stock.h"

/* ── Initialise heap ────────────────────────────────────────── */
void heap_init(OrderHeap *h, int is_max)
{
    h->size       = 0;
    h->is_max_heap = is_max;
}

/* ── Compare two orders based on heap type ──────────────────── */
/* Returns 1 if order a should be ABOVE order b in the heap     */
static int has_priority(const OrderHeap *h,
                        const Order *a, const Order *b)
{
    if (h->is_max_heap) {
        /* Max heap: higher price wins */
        if (a->price != b->price)
            return a->price > b->price;
        /* Tie: earlier timestamp wins (price-time priority) */
        return a->timestamp < b->timestamp;
    } else {
        /* Min heap: lower price wins */
        if (a->price != b->price)
            return a->price < b->price;
        /* Tie: earlier timestamp wins */
        return a->timestamp < b->timestamp;
    }
}

/* ── Swap two heap slots ────────────────────────────────────── */
static void swap(Order *a, Order *b)
{
    Order tmp = *a; *a = *b; *b = tmp;
}

/* ── Sift up after insert  O(log n) ─────────────────────────── */
static void sift_up(OrderHeap *h, int i)
{
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (has_priority(h, &h->data[i], &h->data[parent])) {
            swap(&h->data[i], &h->data[parent]);
            i = parent;
        } else break;
    }
}

/* ── Sift down after pop  O(log n) ──────────────────────────── */
static void sift_down(OrderHeap *h, int i)
{
    while (1) {
        int best  = i;
        int left  = 2 * i + 1;
        int right = 2 * i + 2;

        if (left  < h->size &&
            has_priority(h, &h->data[left],  &h->data[best]))
            best = left;
        if (right < h->size &&
            has_priority(h, &h->data[right], &h->data[best]))
            best = right;

        if (best != i) {
            swap(&h->data[i], &h->data[best]);
            i = best;
        } else break;
    }
}

/* ── Push order into heap  O(log n) ─────────────────────────── */
void heap_push(OrderHeap *h, Order o)
{
    if (h->size >= MAX_HEAP_SIZE) {
        printf(C_RED "  [ERROR] Order book full.\n" C_RESET);
        return;
    }
    h->data[h->size] = o;
    sift_up(h, h->size);
    h->size++;
}

/* ── Pop top order  O(log n) ────────────────────────────────── */
Order heap_pop(OrderHeap *h)
{
    Order top = h->data[0];
    h->size--;
    if (h->size > 0) {
        h->data[0] = h->data[h->size];
        sift_down(h, 0);
    }
    return top;
}

/* ── Peek top without removing  O(1) ────────────────────────── */
Order heap_peek(const OrderHeap *h)
{
    return h->data[0];
}

int heap_empty(const OrderHeap *h)
{
    return h->size == 0;
}

/* ── Remove specific order by ID  O(n) + O(log n) ───────────── */
/*
 *  Heaps do not support O(1) arbitrary removal.
 *  Strategy:
 *  1. Scan for the order ID  — O(n)
 *  2. Replace it with last element
 *  3. Sift up AND sift down to restore heap — O(log n)
 */
int heap_remove_by_id(OrderHeap *h, int order_id)
{
    int idx = -1;
    for (int i = 0; i < h->size; i++) {
        if (h->data[i].order_id == order_id) {
            idx = i;
            break;
        }
    }
    if (idx == -1) return 0; /* not found */

    /* Replace with last element */
    h->size--;
    if (idx <= h->size) {
        h->data[idx] = h->data[h->size];
        sift_up(h, idx);
        sift_down(h, idx);
    }
    return 1;
}

/* ── Display all orders in heap (not sorted) ────────────────── */
void heap_display(const OrderHeap *h)
{
    if (h->size == 0) {
        printf(C_YELLOW "  [INFO] Order book is empty.\n" C_RESET);
        return;
    }

    /* Display sorted copy — do not modify original heap */
    /* Copy heap and extract one by one for sorted display */
    OrderHeap copy = *h;

    printf("  %-10s %-10s %-8s %-10s %-12s %-15s %s\n",
           "Order ID", "Symbol", "Qty", "Price", "Orig Qty",
           "Trader", "Status");
    print_separator('-');

    int rank = 1;
    while (copy.size > 0) {
        Order o = heap_pop(&copy);
        printf("  %-10d %-10s %-8d %-12.2f %-10d %-15s ",
               o.order_id, o.symbol, o.quantity,
               o.price, o.original_quantity, o.trader_id);

        switch (o.status) {
            case STATUS_PENDING:
                printf(C_BGREEN "PENDING\n"   C_RESET); break;
            case STATUS_PARTIAL:
                printf(C_BYELLOW "PARTIAL\n"  C_RESET); break;
            case STATUS_EXECUTED:
                printf(C_CYAN "EXECUTED\n"    C_RESET); break;
            case STATUS_CANCELLED:
                printf(C_RED "CANCELLED\n"    C_RESET); break;
        }
        rank++;
    }
}