/*
 * ================================================================
 *  queue.c  —  Trade History Queue + Order History Linked List
 *
 *  TRADE QUEUE
 *  ───────────
 *  WHY QUEUE?
 *  Trades must be displayed in execution order.
 *  First trade executed → first displayed. Pure FIFO.
 *  Enqueue at rear O(1), display from front O(n).
 *
 *  ORDER HISTORY LINKED LIST
 *  ──────────────────────────
 *  WHY LINKED LIST?
 *  Keeps every order ever placed — pending, executed,
 *  cancelled, partial. Dynamic size, O(1) insert at head.
 *  Used for audit trail and order history display.
 * ================================================================
 */

#include "../include/stock.h"

/* ════════════════════════════════════════════════════════════
 *  TRADE QUEUE
 * ════════════════════════════════════════════════════════════ */

void tq_init(TradeQueue *q)
{
    q->front = q->rear = NULL;
    q->count = 0;
}

/* ── Enqueue at rear  O(1) ──────────────────────────────────── */
void tq_enqueue(TradeQueue *q, Trade t)
{
    TradeNode *node = malloc(sizeof(TradeNode));
    if (!node) {
        fprintf(stderr, C_RED "[ERROR] Queue alloc failed.\n" C_RESET);
        return;
    }
    node->data = t;
    node->next = NULL;

    if (!q->rear) {
        q->front = q->rear = node;
    } else {
        q->rear->next = node;
        q->rear       = node;
    }
    q->count++;
}

/* ── Dequeue from front  O(1) ───────────────────────────────── */
Trade tq_dequeue(TradeQueue *q)
{
    Trade t = q->front->data;
    TradeNode *tmp = q->front;
    q->front = q->front->next;
    if (!q->front) q->rear = NULL;
    free(tmp);
    q->count--;
    return t;
}

int tq_empty(const TradeQueue *q) { return q->count == 0; }

/* ── Display all trades  O(n) ───────────────────────────────── */
void tq_display(const TradeQueue *q)
{
    if (!q->front) {
        printf(C_YELLOW "  [INFO] No trades executed yet.\n" C_RESET);
        return;
    }

    printf("  Total executed trades: " C_BGREEN "%d\n\n" C_RESET,
           q->count);
    printf("  %-8s %-10s %-8s %-12s %-8s %-15s %-15s\n",
           "TradeID","Symbol","Qty","Price","BuyID",
           "BuyTrader","SellTrader");
    print_separator('-');

    const TradeNode *curr = q->front;
    while (curr) {
        print_trade(&curr->data);
        curr = curr->next;
    }
}

/* ── Free all trade nodes  O(n) ─────────────────────────────── */
void tq_free(TradeQueue *q)
{
    while (q->front) {
        TradeNode *tmp = q->front->next;
        free(q->front);
        q->front = tmp;
    }
    q->rear  = NULL;
    q->count = 0;
}

/* ════════════════════════════════════════════════════════════
 *  ORDER HISTORY LINKED LIST
 * ════════════════════════════════════════════════════════════ */

void ol_init(OrderList *l)
{
    l->head  = NULL;
    l->count = 0;
}

/* ── Insert at head  O(1) ───────────────────────────────────── */
void ol_insert(OrderList *l, Order o)
{
    OrderNode *node = malloc(sizeof(OrderNode));
    if (!node) {
        fprintf(stderr, C_RED "[ERROR] List alloc failed.\n" C_RESET);
        return;
    }
    node->data = o;
    node->next = l->head;
    l->head    = node;
    l->count++;
}

/* ── Update order status in history  O(n) ───────────────────── */
void ol_update(OrderList *l, Order o)
{
    OrderNode *curr = l->head;
    while (curr) {
        if (curr->data.order_id == o.order_id) {
            curr->data = o;
            return;
        }
        curr = curr->next;
    }
}

/* ── Display all order history  O(n) ────────────────────────── */
void ol_display(const OrderList *l)
{
    if (!l->head) {
        printf(C_YELLOW "  [INFO] No order history.\n" C_RESET);
        return;
    }
    printf("  Total orders in history: " C_BGREEN "%d\n\n" C_RESET,
           l->count);
    printf("  %-8s %-10s %-5s %-8s %-12s %-15s %s\n",
           "ID","Symbol","Type","Qty","Price","Trader","Status");
    print_separator('-');

    const OrderNode *curr = l->head;
    while (curr) {
        print_order(&curr->data);
        curr = curr->next;
    }
}

/* ── Free all nodes  O(n) ───────────────────────────────────── */
void ol_free(OrderList *l)
{
    OrderNode *curr = l->head;
    while (curr) {
        OrderNode *tmp = curr->next;
        free(curr);
        curr = tmp;
    }
    l->head  = NULL;
    l->count = 0;
}