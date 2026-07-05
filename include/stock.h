/*
 * ================================================================
 *  stock.h  —  Core types & all function declarations
 *  Stock Market Order Matching Engine  |  DSA Project
 * ================================================================
 *
 *  DATA STRUCTURES USED & RATIONALE
 *  ────────────────────────────────────────────────────────────
 *  1. Max Heap       — Buy orders  (highest price at top)
 *  2. Min Heap       — Sell orders (lowest  price at top)
 *  3. Hash Map       — O(1) order lookup by Order ID
 *  4. Queue          — Executed trade history (FIFO)
 *  5. Linked List    — Complete order history (all orders ever)
 *
 *  TIME COMPLEXITY SUMMARY
 *  ────────────────────────────────────────────────────────────
 *  Operation              DS Used         Complexity
 *  ─────────────────────  ──────────────  ──────────────────
 *  Place buy order        Max Heap        O(log n)
 *  Place sell order       Min Heap        O(log n)
 *  Match orders           Both Heaps      O(k log n)
 *  Cancel order           HashMap+Heap    O(log n)
 *  Search order by ID     Hash Map        O(1) average
 *  Display order book     Heap traversal  O(n)
 *  Add trade to history   Queue           O(1)
 *  Display trade history  Queue           O(n)
 *  Market depth           Both Heaps      O(n)
 * ================================================================
 */

#ifndef STOCK_H
#define STOCK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

// ANSI Color Codes
#define C_RESET    "\x1b[0m"
#define C_BOLD     "\x1b[1m"
#define C_RED      "\x1b[31m"
#define C_GREEN    "\x1b[32m"
#define C_YELLOW   "\x1b[33m"
#define C_BLUE     "\x1b[34m"
#define C_MAGENTA  "\x1b[35m"
#define C_CYAN     "\x1b[36m"
#define C_BRED     "\x1b[91m"
#define C_BGREEN   "\x1b[92m"
#define C_BYELLOW  "\x1b[93m"
#define C_BBLUE    "\x1b[94m"
#define C_BCYAN    "\x1b[96m"
#define C_BWHITE   "\x1b[97m"

//Configuration
#define MAX_SYMBOL      16
#define MAX_TRADER_ID   32
#define MAX_HEAP_SIZE   1024
#define HASH_SIZE       2048
#define MAX_DEPTH_LEVELS 10
#define ORDERS_FILE     "orders.dat"
#define TRADES_FILE     "trades.dat"

//Order Types
typedef enum {
    ORDER_BUY  = 0,
    ORDER_SELL = 1
} OrderType;

//Order Status 
typedef enum {
    STATUS_PENDING   = 0,
    STATUS_EXECUTED  = 1,
    STATUS_CANCELLED = 2,
    STATUS_PARTIAL   = 3
} OrderStatus;

// CORE DATA MODELS

// Order — one buy or sell request from a trader
typedef struct {
    int         order_id;
    char        symbol[MAX_SYMBOL];
    OrderType   type;
    int         quantity;
    int         original_quantity;   //keep original for display
    double      price;
    long        timestamp;           //unix timestamp 
    char        trader_id[MAX_TRADER_ID];
    OrderStatus status;
} Order;

//Trade — one executed match between a buy and sell order
typedef struct {
    int    trade_id;
    int    buy_order_id;
    int    sell_order_id;
    char   symbol  [MAX_SYMBOL];
    int    quantity;
    double price;
    long   timestamp;
    char   buy_trader [MAX_TRADER_ID];
    char   sell_trader[MAX_TRADER_ID];
} Trade;

/* ════════════════════════════════════════════════════════════
 *  1 & 2.  MAX HEAP (Buy) + MIN HEAP (Sell)
 *
 *  WHY HEAP?
 *  ─────────
 *  Buy  orders: we always want the HIGHEST price at top
 *               → Max Heap (buyer willing to pay most matched first)
 *  Sell orders: we always want the LOWEST  price at top
 *               → Min Heap (seller willing to accept least matched first)
 *
 *  Both heaps use the same struct — the comparison
 *  function differs (max vs min).
 *
 *  HEAP ARRAY INDEXING
 *  ────────────────────
 *  parent(i) = (i-1)/2
 *  left(i)   = 2*i+1
 *  right(i)  = 2*i+2
 * ════════════════════════════════════════════════════════════ */
typedef struct {
    Order  data[MAX_HEAP_SIZE];
    int    size;
    int    is_max_heap;   /* 1 = max heap (buy), 0 = min heap (sell) */
} OrderHeap;

/* ════════════════════════════════════════════════════════════
 *  3.  HASH MAP  —  O(1) Order ID lookup
 *
 *  WHY HASH MAP?
 *  ─────────────
 *  When a trader cancels order #10043, searching a heap
 *  would be O(n). A hash map gives O(1) average lookup.
 *
 *  COLLISION HANDLING: Separate chaining
 *  Each bucket holds a linked list of entries.
 *  Hash function: order_id % HASH_SIZE
 * ════════════════════════════════════════════════════════════ */
typedef struct hash_entry {
    int               order_id;
    Order             order;
    struct hash_entry *next;    /* chaining for collision */
} HashEntry;

typedef struct {
    HashEntry *buckets[HASH_SIZE];
    int        count;
} HashMap;

// 4.  QUEUE—Executed trade history
typedef struct trade_node {
    Trade            data;
    struct trade_node *next;
} TradeNode;

typedef struct {
    TradeNode *front;
    TradeNode *rear;
    int        count;
} TradeQueue;

//5.  LINKED LIST—Complete order history 
typedef struct order_node {
    Order             data;
    struct order_node *next;
} OrderNode;

typedef struct {
    OrderNode *head;
    int        count;
} OrderList;

//Market Depth Entry — price level summary
typedef struct {
    double price;
    int    total_quantity;
    int    order_count;
} DepthLevel;

//Global ID counters
extern int g_next_order_id;
extern int g_next_trade_id;

//API — Heap (Max and Min)
void   heap_init        (OrderHeap *h, int is_max);
void   heap_push        (OrderHeap *h, Order o);
Order  heap_pop         (OrderHeap *h);
Order  heap_peek        (const OrderHeap *h);
int    heap_empty       (const OrderHeap *h);
int    heap_remove_by_id(OrderHeap *h, int order_id);
void   heap_display     (const OrderHeap *h);

//API — Hash Map
void      hmap_init   (HashMap *m);
void      hmap_insert (HashMap *m, Order o);
Order    *hmap_search (HashMap *m, int order_id);
int       hmap_delete (HashMap *m, int order_id);
void      hmap_update (HashMap *m, Order o);
void      hmap_free   (HashMap *m);

//API — Trade Queue
void   tq_init    (TradeQueue *q);
void   tq_enqueue (TradeQueue *q, Trade t);
Trade  tq_dequeue (TradeQueue *q);
void   tq_display (const TradeQueue *q);
int    tq_empty   (const TradeQueue *q);
void   tq_free    (TradeQueue *q);

//API — Order History Linked List
void   ol_init    (OrderList *l);
void   ol_insert  (OrderList *l, Order o);
void   ol_update  (OrderList *l, Order o);
void   ol_display (const OrderList *l);
void   ol_free    (OrderList *l);

//API — Matching Engine
void match_orders (OrderHeap *buy_heap,
                   OrderHeap *sell_heap,
                   TradeQueue *trade_queue,
                   HashMap   *hmap,
                   OrderList *history);

//API — Market Depth
void display_market_depth (const OrderHeap *buy_heap,
                           const OrderHeap *sell_heap,
                           const char *symbol);

//API — File I/O
void file_save_orders (const OrderHeap *buy_heap,
                       const OrderHeap *sell_heap);
void file_save_trades (const TradeQueue *q);
void file_load_orders (OrderHeap *buy_heap,
                       OrderHeap *sell_heap,
                       HashMap   *hmap,
                       OrderList *history);
void file_load_trades (TradeQueue *q);

//API — UI
void   print_header    (void);
void   print_menu      (void);
void   print_order     (const Order *o);
void   print_trade     (const Trade *t);
void   print_separator (char ch);
void   clear_input     (void);
Order  prompt_order    (OrderType type);
void   enable_ansi     (void);

#endif //STOCK_H
