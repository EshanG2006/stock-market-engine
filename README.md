# Stock Market Order Matching Engine

A console-based order matching engine in C demonstrating 5 data structures.

## Data Structures Used
| Structure    | Purpose                        | Complexity     |
|-------------|-------------------------------|----------------|
| Max-Heap     | Buy orders (highest price first) | O(log n)     |
| Min-Heap     | Sell orders (lowest price first) | O(log n)     |
| Hash Map     | O(1) order lookup by ID        | O(1) average   |
| Queue        | Executed trade history (FIFO)  | O(1)           |
| Linked List  | Complete order history         | O(1) insert    |

## How to Compile
```bash
gcc -Wall -O2 -Iinclude src/main.c src/heap.c src/hashmap.c \
src/queue.c src/matching.c src/file_io.c src/ui.c -lm -o stock
```

## How to Run
```bash
./stock        # Linux/Mac
stock          # Windows
```

## Features
- Place buy and sell orders
- Automatic price-time priority matching
- Partial order fill handling
- O(1) order cancellation via HashMap
- Market depth display
- Trade history queue
- Binary file persistence
- ANSI color coded terminal UI