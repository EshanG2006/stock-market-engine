/*
 * ================================================================
 *  file_io.c  —  Binary file persistence
 *  Save/load pending orders and trade history
 * ================================================================
 */

#include "../include/stock.h"

/* ── Save pending orders from both heaps ────────────────────── */
void file_save_orders(const OrderHeap *buy_heap,
                      const OrderHeap *sell_heap)
{
    FILE *fp = fopen(ORDERS_FILE, "wb");
    if (!fp) {
        fprintf(stderr, C_RED "  [ERROR] Cannot open %s\n"
                C_RESET, ORDERS_FILE);
        return;
    }

    /* Write buy orders */
    fwrite(&buy_heap->size,  sizeof(int), 1, fp);
    fwrite(buy_heap->data,   sizeof(Order),
           buy_heap->size, fp);

    /* Write sell orders */
    fwrite(&sell_heap->size, sizeof(int), 1, fp);
    fwrite(sell_heap->data,  sizeof(Order),
           sell_heap->size, fp);

    /* Save next order ID counter */
    fwrite(&g_next_order_id, sizeof(int), 1, fp);

    fclose(fp);
    printf(C_BGREEN "  [OK] %d buy + %d sell orders saved.\n"
           C_RESET, buy_heap->size, sell_heap->size);
}

/* ── Save executed trades from queue ────────────────────────── */
void file_save_trades(const TradeQueue *q)
{
    FILE *fp = fopen(TRADES_FILE, "wb");
    if (!fp) {
        fprintf(stderr, C_RED "  [ERROR] Cannot open %s\n"
                C_RESET, TRADES_FILE);
        return;
    }

    fwrite(&q->count, sizeof(int), 1, fp);

    const TradeNode *curr = q->front;
    while (curr) {
        fwrite(&curr->data, sizeof(Trade), 1, fp);
        curr = curr->next;
    }

    /* Save next trade ID counter */
    fwrite(&g_next_trade_id, sizeof(int), 1, fp);

    fclose(fp);
    printf(C_BGREEN "  [OK] %d trade(s) saved.\n"
           C_RESET, q->count);
}

/* ── Load orders from file ───────────────────────────────────── */
void file_load_orders(OrderHeap *buy_heap,
                      OrderHeap *sell_heap,
                      HashMap   *hmap,
                      OrderList *history)
{
    FILE *fp = fopen(ORDERS_FILE, "rb");
    if (!fp) return;

    int buy_count = 0, sell_count = 0;

    if (fread(&buy_count, sizeof(int), 1, fp) != 1) {
        fclose(fp); return;
    }
    Order o;
    for (int i = 0; i < buy_count; i++) {
        if (fread(&o, sizeof(Order), 1, fp) == 1) {
            heap_push(buy_heap, o);
            hmap_insert(hmap, o);
            ol_insert(history, o);
        }
    }

    if (fread(&sell_count, sizeof(int), 1, fp) != 1) {
        fclose(fp); return;
    }
    for (int i = 0; i < sell_count; i++) {
        if (fread(&o, sizeof(Order), 1, fp) == 1) {
            heap_push(sell_heap, o);
            hmap_insert(hmap, o);
            ol_insert(history, o);
        }
    }

    fread(&g_next_order_id, sizeof(int), 1, fp);
    fclose(fp);

    printf(C_BGREEN "  [OK] Loaded %d buy + %d sell orders.\n"
           C_RESET, buy_count, sell_count);
}

/* ── Load trades from file ───────────────────────────────────── */
void file_load_trades(TradeQueue *q)
{
    FILE *fp = fopen(TRADES_FILE, "rb");
    if (!fp) return;

    int count = 0;
    if (fread(&count, sizeof(int), 1, fp) != 1) {
        fclose(fp); return;
    }

    Trade t;
    for (int i = 0; i < count; i++) {
        if (fread(&t, sizeof(Trade), 1, fp) == 1)
            tq_enqueue(q, t);
    }

    fread(&g_next_trade_id, sizeof(int), 1, fp);
    fclose(fp);

    printf(C_BGREEN "  [OK] Loaded %d trade(s).\n" C_RESET, count);
}