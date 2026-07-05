/*
 * ================================================================
 *  matching.c  —  Order Matching Engine + Market Depth
 *
 *  THIS IS THE HEART OF THE PROJECT.
 *
 *  MATCHING ALGORITHM (Price-Time Priority)
 *  ──────────────────────────────────────────
 *  This is the same algorithm used by NSE and BSE.
 *
 *  Rules:
 *  1. Best buy  price = highest (max heap top)
 *  2. Best sell price = lowest  (min heap top)
 *  3. If best_buy.price >= best_sell.price → MATCH
 *  4. Trade price = sell price (seller sets the price)
 *  5. Trade quantity = min(buy.qty, sell.qty)
 *  6. Handle partial fills — keep remainder alive
 *  7. Continue matching until no more matches possible
 *
 *  PARTIAL FILL EXAMPLE
 *  ──────────────────────
 *  Buy  Order: 100 shares @ ₹500
 *  Sell Order:  60 shares @ ₹495
 *
 *  Match: 60 shares @ ₹495  (sell price)
 *  Result:
 *    Sell order → EXECUTED (fully filled, removed from heap)
 *    Buy  order → PARTIAL  (40 shares remain, stays in heap)
 *
 *  COMPLEXITY
 *  ──────────
 *  Each match iteration: O(log n) for heap pop + push
 *  k matches total:      O(k log n)
 * ================================================================
 */

#include "../include/stock.h"

/* Global ID counters */
int g_next_order_id = 1000;
int g_next_trade_id = 1;

/* ════════════════════════════════════════════════════════════
 *  Core Matching Function
 * ════════════════════════════════════════════════════════════ */
void match_orders(OrderHeap  *buy_heap,
                  OrderHeap  *sell_heap,
                  TradeQueue *trade_queue,
                  HashMap    *hmap,
                  OrderList  *history)
{
    int matches_found = 0;

    printf("\n");
    print_separator('=');
    printf(C_BOLD C_BCYAN "  ⚡ MATCHING ENGINE RUNNING...\n" C_RESET);
    print_separator('-');

    while (!heap_empty(buy_heap) && !heap_empty(sell_heap)) {

        Order buy  = heap_peek(buy_heap);
        Order sell = heap_peek(sell_heap);

        /* Skip if different symbols — only match same stock */
        if (strcmp(buy.symbol, sell.symbol) != 0) {
            /*
             * In a real engine we would have separate heaps
             * per symbol. For this project we skip cross-symbol.
             * In interview: explain this limitation and solution.
             */
            break;
        }

        /* Check if prices cross — core matching condition */
        if (buy.price < sell.price) {
            printf("  " C_YELLOW "No match: Best buy ₹%.2f < "
                   "Best sell ₹%.2f\n" C_RESET,
                   buy.price, sell.price);
            break;
        }

        /* ── MATCH FOUND ─────────────────────────────────── */
        matches_found++;

        /* Pop both orders from heaps */
        buy  = heap_pop(buy_heap);
        sell = heap_pop(sell_heap);

        /* Determine trade quantity */
        int trade_qty = (buy.quantity < sell.quantity)
                        ? buy.quantity : sell.quantity;

        /* Trade price = sell price (price improvement for buyer) */
        double trade_price = sell.price;

        /* ── Create and record the trade ─────────────────── */
        Trade trade;
        trade.trade_id     = g_next_trade_id++;
        trade.buy_order_id = buy.order_id;
        trade.sell_order_id= sell.order_id;
        strncpy(trade.symbol,      buy.symbol,     MAX_SYMBOL - 1);
        strncpy(trade.buy_trader,  buy.trader_id,  MAX_TRADER_ID - 1);
        strncpy(trade.sell_trader, sell.trader_id, MAX_TRADER_ID - 1);
        trade.quantity  = trade_qty;
        trade.price     = trade_price;
        trade.timestamp = (long)time(NULL);

        tq_enqueue(trade_queue, trade);

        /* Print match details */
        printf("\n  " C_BGREEN "✓ TRADE EXECUTED\n" C_RESET);
        printf("  Trade #%-6d | %s | %d shares @ ₹%.2f\n",
               trade.trade_id, trade.symbol,
               trade_qty, trade_price);
        printf("  Buyer : %-15s (Order #%d)\n",
               buy.trader_id,  buy.order_id);
        printf("  Seller: %-15s (Order #%d)\n",
               sell.trader_id, sell.order_id);
        printf("  Value : " C_BYELLOW "₹%.2f\n" C_RESET,
               trade_qty * trade_price);

        /* ── Update order quantities ──────────────────────── */
        buy.quantity  -= trade_qty;
        sell.quantity -= trade_qty;

        /* ── Handle partial fills ─────────────────────────── */

        /* Update BUY order */
        if (buy.quantity > 0) {
            /* Partial fill — put remainder back in heap */
            buy.status = STATUS_PARTIAL;
            heap_push(buy_heap, buy);
            hmap_update(hmap, buy);
            ol_update(history, buy);
            printf("  " C_CYAN "→ Buy  order #%d partially filled."
                   " %d shares remain.\n" C_RESET,
                   buy.order_id, buy.quantity);
        } else {
            /* Fully executed */
            buy.status = STATUS_EXECUTED;
            hmap_update(hmap, buy);
            ol_update(history, buy);
            printf("  " C_CYAN "→ Buy  order #%d fully executed.\n"
                   C_RESET, buy.order_id);
        }

        /* Update SELL order */
        if (sell.quantity > 0) {
            sell.status = STATUS_PARTIAL;
            heap_push(sell_heap, sell);
            hmap_update(hmap, sell);
            ol_update(history, sell);
            printf("  " C_CYAN "→ Sell order #%d partially filled."
                   " %d shares remain.\n" C_RESET,
                   sell.order_id, sell.quantity);
        } else {
            sell.status = STATUS_EXECUTED;
            hmap_update(hmap, sell);
            ol_update(history, sell);
            printf("  " C_CYAN "→ Sell order #%d fully executed.\n"
                   C_RESET, sell.order_id);
        }

        print_separator('-');
    }

    if (matches_found == 0) {
        printf("  " C_YELLOW "No matching orders found.\n" C_RESET);
        printf("  Best buy : %s\n",
               heap_empty(buy_heap)  ? "None" : "Check buy book");
        printf("  Best sell: %s\n",
               heap_empty(sell_heap) ? "None" : "Check sell book");
    } else {
        printf("\n  " C_BGREEN "Matching complete. "
               "%d trade(s) executed.\n" C_RESET, matches_found);
    }
    print_separator('=');
}

/* ════════════════════════════════════════════════════════════
 *  Market Depth Display
 *
 *  Shows aggregated quantity at each price level.
 *  This is what traders see on Zerodha/Groww order book.
 *
 *  Example output:
 *  SELL side (lowest first):
 *    ₹502.00  |  300 shares  |  2 orders
 *    ₹501.00  |  150 shares  |  1 order
 *  ─────────── SPREAD = ₹1.00 ────────────
 *  BUY  side (highest first):
 *    ₹500.00  |  200 shares  |  2 orders
 *    ₹499.50  |  100 shares  |  1 order
 * ════════════════════════════════════════════════════════════ */
void display_market_depth(const OrderHeap *buy_heap,
                          const OrderHeap *sell_heap,
                          const char *symbol)
{
    printf("\n");
    print_separator('=');
    printf(C_BOLD C_BCYAN
           "  📊 MARKET DEPTH  —  %s\n" C_RESET, symbol);
    print_separator('=');

    /* ── Aggregate sell side (copy heap, extract sorted) ─── */
    DepthLevel sell_levels[MAX_DEPTH_LEVELS];
    int        sell_count = 0;

    OrderHeap sell_copy = *sell_heap;
    while (!heap_empty(&sell_copy) &&
           sell_count < MAX_DEPTH_LEVELS) {
        Order o = heap_pop(&sell_copy);
        if (strcmp(o.symbol, symbol) != 0) continue;

        /* Check if price level exists */
        int found = 0;
        for (int i = 0; i < sell_count; i++) {
            if (sell_levels[i].price == o.price) {
                sell_levels[i].total_quantity += o.quantity;
                sell_levels[i].order_count++;
                found = 1;
                break;
            }
        }
        if (!found && sell_count < MAX_DEPTH_LEVELS) {
            sell_levels[sell_count].price          = o.price;
            sell_levels[sell_count].total_quantity = o.quantity;
            sell_levels[sell_count].order_count    = 1;
            sell_count++;
        }
    }

    /* ── Aggregate buy side ─────────────────────────────── */
    DepthLevel buy_levels[MAX_DEPTH_LEVELS];
    int        buy_count = 0;

    OrderHeap buy_copy = *buy_heap;
    while (!heap_empty(&buy_copy) &&
           buy_count < MAX_DEPTH_LEVELS) {
        Order o = heap_pop(&buy_copy);
        if (strcmp(o.symbol, symbol) != 0) continue;

        int found = 0;
        for (int i = 0; i < buy_count; i++) {
            if (buy_levels[i].price == o.price) {
                buy_levels[i].total_quantity += o.quantity;
                buy_levels[i].order_count++;
                found = 1;
                break;
            }
        }
        if (!found && buy_count < MAX_DEPTH_LEVELS) {
            buy_levels[buy_count].price          = o.price;
            buy_levels[buy_count].total_quantity = o.quantity;
            buy_levels[buy_count].order_count    = 1;
            buy_count++;
        }
    }

    /* ── Print sell side (show highest sell at top) ─────── */
    printf("\n  " C_BRED "SELL ORDERS (lowest ask first)\n" C_RESET);
    printf("  %-14s %-14s %s\n", "Price (₹)",
           "Quantity", "Orders");
    print_separator('-');

    if (sell_count == 0) {
        printf("  " C_YELLOW "  No sell orders\n" C_RESET);
    } else {
        /* Show in reverse (highest first for sell side display) */
        for (int i = sell_count - 1; i >= 0; i--) {
            printf("  " C_BRED "%-14.2f" C_RESET
                   " %-14d %d\n",
                   sell_levels[i].price,
                   sell_levels[i].total_quantity,
                   sell_levels[i].order_count);
        }
    }

    /* ── Spread ─────────────────────────────────────────── */
    printf("\n");
    if (buy_count > 0 && sell_count > 0) {
        double spread = sell_levels[0].price - buy_levels[0].price;
        printf("  " C_BOLD "Spread: ₹%.2f" C_RESET
               "  (Best ask - Best bid)\n\n", spread);
    } else {
        printf("  " C_YELLOW "Spread: N/A\n\n" C_RESET);
    }

    /* ── Print buy side ─────────────────────────────────── */
    printf("  " C_BGREEN "BUY ORDERS (highest bid first)\n" C_RESET);
    printf("  %-14s %-14s %s\n", "Price (₹)",
           "Quantity", "Orders");
    print_separator('-');

    if (buy_count == 0) {
        printf("  " C_YELLOW "  No buy orders\n" C_RESET);
    } else {
        for (int i = 0; i < buy_count; i++) {
            printf("  " C_BGREEN "%-14.2f" C_RESET
                   " %-14d %d\n",
                   buy_levels[i].price,
                   buy_levels[i].total_quantity,
                   buy_levels[i].order_count);
        }
    }
    printf("\n");
    print_separator('=');
}