/*
 * ================================================================
 *  ui.c  —  Display helpers, prompts, colors
 * ================================================================
 */

#include "../include/stock.h"

#ifdef _WIN32
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

void enable_ansi(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD m = 0;
    GetConsoleMode(h, &m);
    SetConsoleMode(h, m | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
#else
void enable_ansi(void) {}
#endif

/* ── Separator ──────────────────────────────────────────────── */
void print_separator(char ch)
{
    printf("  ");
    for (int i = 0; i < 72; i++) putchar(ch);
    printf("\n");
}

/* ── Header ─────────────────────────────────────────────────── */
void print_header(void)
{
    printf("\n");
    print_separator('=');
    printf(C_BOLD C_BYELLOW
           "    💹  STOCK MARKET ORDER MATCHING ENGINE  💹\n"
           C_RESET);
    printf(C_YELLOW
           "    Max-Heap · Min-Heap · HashMap · Queue · Linked List\n"
           C_RESET);
    print_separator('=');
    printf("\n");
}

/* ── Menu ───────────────────────────────────────────────────── */
void print_menu(void)
{
    printf("\n");
    print_separator('=');
    printf(C_BOLD "  TRADING CONSOLE\n" C_RESET);
    print_separator('-');
    printf(C_BGREEN  "  ── Order Placement ────────────────────────────────\n" C_RESET);
    printf("   1.  Place Buy  Order\n");
    printf("   2.  Place Sell Order\n");
    printf(C_BCYAN   "  ── Order Management ───────────────────────────────\n" C_RESET);
    printf("   3.  Match Orders          " C_CYAN "(Price-Time Priority)\n" C_RESET);
    printf("   4.  Cancel Order\n");
    printf("   5.  Search Order by ID   " C_CYAN "(HashMap O(1))\n"         C_RESET);
    printf(C_BYELLOW "  ── Order Book ─────────────────────────────────────\n" C_RESET);
    printf("   6.  Display Buy  Book    " C_YELLOW "(Max-Heap)\n"            C_RESET);
    printf("   7.  Display Sell Book    " C_YELLOW "(Min-Heap)\n"            C_RESET);
    printf("   8.  Display Order History" C_YELLOW "(Linked List)\n"         C_RESET);
    printf(C_BBLUE   "  ── Analytics ──────────────────────────────────────\n" C_RESET);
    printf("   9.  Display Executed Trades\n");
    printf("  10.  Display Market Depth\n");
    printf(C_BWHITE  "  ── System ─────────────────────────────────────────\n" C_RESET);
    printf("  11.  Save Data\n");
    printf(C_RED "   0.  Exit\n" C_RESET);
    print_separator('=');
    printf("  Enter choice: ");
}

/* ── Print one order ────────────────────────────────────────── */
void print_order(const Order *o)
{
    const char *type_color = (o->type == ORDER_BUY)
                             ? C_BGREEN : C_BRED;
    const char *type_str   = (o->type == ORDER_BUY)
                             ? "BUY" : "SELL";

    const char *status_str;
    const char *status_color;
    switch (o->status) {
        case STATUS_PENDING:
            status_str = "PENDING";   status_color = C_BGREEN;  break;
        case STATUS_PARTIAL:
            status_str = "PARTIAL";   status_color = C_BYELLOW; break;
        case STATUS_EXECUTED:
            status_str = "EXECUTED";  status_color = C_CYAN;    break;
        case STATUS_CANCELLED:
            status_str = "CANCELLED"; status_color = C_RED;     break;
        default:
            status_str = "UNKNOWN";   status_color = C_RESET;
    }

    printf("  #%-7d %s%-5s%s %-10s qty:%-6d ₹%-10.2f %-15s %s%s%s\n",
           o->order_id,
           type_color, type_str, C_RESET,
           o->symbol,
           o->quantity,
           o->price,
           o->trader_id,
           status_color, status_str, C_RESET);
}

/* ── Print one trade ────────────────────────────────────────── */
void print_trade(const Trade *t)
{
    printf("  #%-7d %-10s qty:%-6d ₹%-10.2f "
           "Buy:#%-6d " C_BGREEN "%-12s" C_RESET
           " Sell:#%-6d " C_BRED  "%-12s\n" C_RESET,
           t->trade_id,
           t->symbol,
           t->quantity,
           t->price,
           t->buy_order_id,
           t->buy_trader,
           t->sell_order_id,
           t->sell_trader);
}

/* ── Clear stdin ────────────────────────────────────────────── */
void clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* ── Prompt for a new order ─────────────────────────────────── */
Order prompt_order(OrderType type)
{
    Order o;
    memset(&o, 0, sizeof(o));

    o.type      = type;
    o.order_id  = g_next_order_id++;
    o.timestamp = (long)time(NULL);
    o.status    = STATUS_PENDING;

    printf("  Stock Symbol (e.g. RELIANCE, TCS, INFY): ");
    fgets(o.symbol, MAX_SYMBOL, stdin);
    o.symbol[strcspn(o.symbol, "\n")] = 0;

    /* Convert to uppercase */
    for (int i = 0; o.symbol[i]; i++)
        if (o.symbol[i] >= 'a' && o.symbol[i] <= 'z')
            o.symbol[i] -= 32;

    printf("  Quantity (shares)                       : ");
    if (scanf("%d", &o.quantity) != 1) o.quantity = 0;
    clear_input();

    printf("  Price per share (₹)                     : ");
    if (scanf("%lf", &o.price) != 1) o.price = 0;
    clear_input();

    printf("  Trader ID                               : ");
    fgets(o.trader_id, MAX_TRADER_ID, stdin);
    o.trader_id[strcspn(o.trader_id, "\n")] = 0;

    o.original_quantity = o.quantity;

    return o;
}