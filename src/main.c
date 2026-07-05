/*
 * ================================================================
 *  main.c  —  Entry point & menu controller
 *  Stock Market Order Matching Engine  |  DSA Project
 *
 *  Compile (Windows MinGW):
 *    gcc -Wall -O2 -Iinclude src/main.c src/heap.c
 *        src/hashmap.c src/queue.c src/matching.c
 *        src/file_io.c src/ui.c -lm -o stock
 *
 *  ARCHITECTURE
 *  ─────────────────────────────────────────────────────────
 *  ┌──────────────────────────────────────────────────────┐
 *  │  Buy  Orders  ───→  Max Heap  (highest price first)  │
 *  │  Sell Orders  ───→  Min Heap  (lowest  price first)  │
 *  │  Any Order    ───→  HashMap   (O(1) lookup by ID)    │
 *  │  Any Order    ───→  LinkedList (full history)        │
 *  │  Executed     ───→  Queue     (FIFO trade record)    │
 *  │  Persistence  ←──→  Binary files                     │
 *  └──────────────────────────────────────────────────────┘
 * ================================================================
 */

#include "../include/stock.h"

int main(void)
{
    enable_ansi();

    /* ── Initialise all data structures ──────────────────── */
    OrderHeap  buy_heap,  sell_heap;
    HashMap    hmap;
    TradeQueue trade_queue;
    OrderList  history;

    heap_init(&buy_heap,  1);   /* 1 = max heap */
    heap_init(&sell_heap, 0);   /* 0 = min heap */
    hmap_init(&hmap);
    tq_init(&trade_queue);
    ol_init(&history);

    print_header();

    /* ── Auto-load persisted data ─────────────────────────── */
    printf("  Loading saved data...\n");
    file_load_orders(&buy_heap, &sell_heap, &hmap, &history);
    file_load_trades(&trade_queue);
    printf("\n");

    int choice;
    do {
        print_menu();
        if (scanf("%d", &choice) != 1) { clear_input(); continue; }
        clear_input();
        printf("\n");

        switch (choice) {

        /* ───────── 1. Place Buy Order ───────────────────── */
        case 1: {
            print_separator('=');
            printf(C_BOLD C_BGREEN "  PLACE BUY ORDER\n" C_RESET);
            print_separator('-');
            printf("\n");

            Order o = prompt_order(ORDER_BUY);

            if (strlen(o.symbol) == 0 || o.quantity <= 0 ||
                o.price <= 0) {
                printf(C_RED "\n  [ERROR] Invalid order details."
                       " All fields required.\n" C_RESET);
                break;
            }

            heap_push(&buy_heap, o);
            hmap_insert(&hmap, o);
            ol_insert(&history, o);

            printf(C_BGREEN
                   "\n  [OK] Buy order #%d placed.\n"
                   "       %d shares of %s @ ₹%.2f\n"
                   C_RESET,
                   o.order_id, o.quantity,
                   o.symbol, o.price);
            break;
        }

        /* ───────── 2. Place Sell Order ──────────────────── */
        case 2: {
            print_separator('=');
            printf(C_BOLD C_BRED "  PLACE SELL ORDER\n" C_RESET);
            print_separator('-');
            printf("\n");

            Order o = prompt_order(ORDER_SELL);

            if (strlen(o.symbol) == 0 || o.quantity <= 0 ||
                o.price <= 0) {
                printf(C_RED "\n  [ERROR] Invalid order details.\n"
                       C_RESET);
                break;
            }

            heap_push(&sell_heap, o);
            hmap_insert(&hmap, o);
            ol_insert(&history, o);

            printf(C_BGREEN
                   "\n  [OK] Sell order #%d placed.\n"
                   "       %d shares of %s @ ₹%.2f\n"
                   C_RESET,
                   o.order_id, o.quantity,
                   o.symbol, o.price);
            break;
        }

        /* ───────── 3. Match Orders ──────────────────────── */
        case 3: {
            if (heap_empty(&buy_heap) &&
                heap_empty(&sell_heap)) {
                printf(C_YELLOW
                       "  [INFO] No orders to match.\n" C_RESET);
                break;
            }
            match_orders(&buy_heap, &sell_heap,
                         &trade_queue, &hmap, &history);
            break;
        }

        /* ───────── 4. Cancel Order ──────────────────────── */
        case 4: {
            print_separator('=');
            printf(C_BOLD "  CANCEL ORDER\n" C_RESET);
            print_separator('-');

            int id;
            printf("\n  Enter Order ID to cancel: ");
            if (scanf("%d", &id) != 1) { clear_input(); break; }
            clear_input();

            Order *found = hmap_search(&hmap, id);
            if (!found) {
                printf(C_RED
                       "  [ERROR] Order #%d not found.\n"
                       C_RESET, id);
                break;
            }
            if (found->status == STATUS_EXECUTED) {
                printf(C_YELLOW
                       "  [WARN] Order #%d already executed."
                       " Cannot cancel.\n" C_RESET, id);
                break;
            }
            if (found->status == STATUS_CANCELLED) {
                printf(C_YELLOW
                       "  [WARN] Order #%d already cancelled.\n"
                       C_RESET, id);
                break;
            }

            /* Remove from appropriate heap */
            if (found->type == ORDER_BUY)
                heap_remove_by_id(&buy_heap, id);
            else
                heap_remove_by_id(&sell_heap, id);

            /* Update status */
            found->status = STATUS_CANCELLED;
            hmap_update(&hmap, *found);
            ol_update(&history, *found);

            printf(C_BGREEN
                   "  [OK] Order #%d cancelled successfully.\n"
                   C_RESET, id);
            break;
        }

        /* ───────── 5. Search Order ──────────────────────── */
        case 5: {
            print_separator('=');
            printf(C_BOLD "  SEARCH ORDER  " C_CYAN
                   "(HashMap O(1))\n" C_RESET);
            print_separator('-');

            int id;
            printf("\n  Enter Order ID: ");
            if (scanf("%d", &id) != 1) { clear_input(); break; }
            clear_input();

            Order *found = hmap_search(&hmap, id);
            if (found) {
                printf(C_BGREEN "\n  Order found:\n\n" C_RESET);
                print_order(found);
                printf("\n  Full details:\n");
                printf("  Symbol   : %s\n",   found->symbol);
                printf("  Type     : %s\n",
                       found->type == ORDER_BUY ? "BUY" : "SELL");
                printf("  Quantity : %d / %d shares remaining\n",
                       found->quantity,
                       found->original_quantity);
                printf("  Price    : ₹%.2f\n", found->price);
                printf("  Trader   : %s\n",    found->trader_id);
            } else {
                printf(C_RED
                       "  [INFO] Order #%d not found.\n"
                       C_RESET, id);
            }
            break;
        }

        /* ───────── 6. Display Buy Book ──────────────────── */
        case 6: {
            print_separator('=');
            printf(C_BOLD "  BUY ORDER BOOK  " C_BGREEN
                   "(Max-Heap — highest price first)\n" C_RESET);
            print_separator('-');
            printf("\n");
            heap_display(&buy_heap);
            break;
        }

        /* ───────── 7. Display Sell Book ─────────────────── */
        case 7: {
            print_separator('=');
            printf(C_BOLD "  SELL ORDER BOOK  " C_BRED
                   "(Min-Heap — lowest price first)\n" C_RESET);
            print_separator('-');
            printf("\n");
            heap_display(&sell_heap);
            break;
        }

        /* ───────── 8. Display Order History ─────────────── */
        case 8: {
            print_separator('=');
            printf(C_BOLD "  ORDER HISTORY  " C_YELLOW
                   "(Linked List — all orders)\n" C_RESET);
            print_separator('-');
            printf("\n");
            ol_display(&history);
            break;
        }

        /* ───────── 9. Display Executed Trades ───────────── */
        case 9: {
            print_separator('=');
            printf(C_BOLD "  EXECUTED TRADES  " C_CYAN
                   "(Queue — FIFO)\n" C_RESET);
            print_separator('-');
            printf("\n");
            tq_display(&trade_queue);
            break;
        }

        /* ───────── 10. Market Depth ─────────────────────── */
        case 10: {
            char symbol[MAX_SYMBOL];
            printf("  Enter stock symbol (e.g. RELIANCE): ");
            fgets(symbol, MAX_SYMBOL, stdin);
            symbol[strcspn(symbol, "\n")] = 0;
            for (int i = 0; symbol[i]; i++)
                if (symbol[i] >= 'a' && symbol[i] <= 'z')
                    symbol[i] -= 32;

            display_market_depth(&buy_heap, &sell_heap, symbol);
            break;
        }

        /* ───────── 11. Save Data ────────────────────────── */
        case 11: {
            print_separator('=');
            printf(C_BOLD "  SAVING DATA\n" C_RESET);
            print_separator('-');
            printf("\n");
            file_save_orders(&buy_heap, &sell_heap);
            file_save_trades(&trade_queue);
            break;
        }

        /* ───────── 0. Exit ──────────────────────────────── */
        case 0: {
            printf("  Auto-saving...\n");
            file_save_orders(&buy_heap, &sell_heap);
            file_save_trades(&trade_queue);
            printf(C_BYELLOW
                   "\n  Markets closed. Goodbye! 💹\n\n"
                   C_RESET);
            break;
        }

        default:
            printf(C_RED
                   "  [ERROR] Invalid choice. Enter 0-11.\n"
                   C_RESET);
        }

    } while (choice != 0);

    /* ── Cleanup ─────────────────────────────────────────── */
    hmap_free(&hmap);
    tq_free(&trade_queue);
    ol_free(&history);

    return 0;
}