# UPI ID Directory

**Capstone AAT: Code a Data Structure into a Real-Life Application**
Course: 1BAI303 Data Structures and Applications · III Semester · 2026-27
Data structure: **Hash table with separate chaining**, written from scratch in C

- Repository: https://github.com/rensondsilvafocus-art/Capstone-Project
- Web visualiser (demo): https://rensondsilvafocus-art.github.io/Capstone-Project/



## 1. The problem

When you pay with UPI you type an ID such as `aman@okaxis`. The payment system must find that account **instantly** among millions, refuse duplicate IDs at registration, and keep up with accounts being created and removed all the time.

This project is a small model of that directory. A user can register a UPI ID, look it up, pay another UPI ID, update a phone number, and delete an ID. The hash table is the heart of the program: every operation goes through it.

## 2. Why a hash table with chaining

UPI IDs are always searched by their **exact value**, never by range or in sorted order. That is the case hash tables are built for.

| Option | Lookup | Why it was not chosen |
|---|---|---|
| Unsorted array or linked list | O(n) | Far too slow for millions of IDs |
| Sorted array + binary search | O(log n) | Insert and delete need O(n) shifting |
| Binary search tree | O(log n) average, O(n) worst | Slower than hashing, and degenerates if IDs are inserted in sorted order |
| **Hash table + chaining** | **O(1) average** | Chosen |

Chaining was preferred over open addressing because deletion is simply unlinking a node, there is no clustering, and performance degrades gradually as the table fills.

## 3. How it works

- **Key:** the UPI ID, trimmed and converted to lowercase, so `Aman@OkAxis` and `aman@okaxis` are the same account.
- **Node:** UPI ID, name, phone, balance and a `next` pointer.
- **Hash function:** djb2 (`h = h * 33 + c`), then `h % capacity` to choose a bucket.
- **Collisions:** each bucket holds a linked list (chain). A new node is inserted at the head of its chain.
- **Resizing:** the table starts with 8 buckets. When `(size + 1) / capacity` would exceed 0.75, the table doubles and every node is relinked into the new bucket array (rehash).

## 4. Operations and complexity

n = accounts stored, L = length of the UPI ID, m = number of buckets.

| Operation | Average | Worst | Notes |
|---|---|---|---|
| Hash a key | O(L) | O(L) | One pass over the characters |
| Register (insert) | O(1) amortised | O(n) | Includes the duplicate check. The worst case is a rehash or one long chain |
| Look up (search) | O(1) | O(n) | Worst case: every key lands in one chain |
| Pay | O(1) | O(n) | Two searches, then two balance updates |
| Update phone | O(1) | O(n) | One search |
| Delete | O(1) | O(n) | Search with a `prev` pointer, then unlink |
| Rehash | O(n) | O(n) | Every node is moved once |
| Display / statistics | O(m + n) | O(m + n) | Walks all buckets |

## 5. Edge cases handled

- **Empty table:** display, lookup and delete report "empty" or "not found" safely.
- **Duplicate UPI ID:** rejected at registration (case-insensitive).
- **Not found:** lookup, pay, update and delete all report it.
- **Invalid input:**
  - UPI format: `handle@bank`, exactly one `@`, allowed characters only.
  - Name, and a 10-digit mobile number starting with 6 to 9.
  - Non-numeric or negative amounts, and bad menu choices.
- **Payments:** you cannot pay yourself, the amount must be above zero, an insufficient balance is rejected, and the receiver is checked before any money moves.
- **Over-long input** is flushed so it cannot spill into the next prompt.
- **Memory:** `malloc` and `calloc` results are checked, and everything is freed on exit.

## 6. Project structure

```
Capstone-Project/
├── hashtable.h / hashtable.c   Part 1  hash table core
├── input.h     / input.c       Part 2  safe input and validation
├── actions.h   / actions.c     Part 3  register, lookup, pay, update, delete
├── report.h    / report.c      Part 4  display, statistics, demo data
├── main.c                      Part 4  menu loop
├── docs/                       Web visualiser (HTML, CSS, JS)
│   ├── index.html
│   ├── style.css
│   └── app.js
├── README.md
└── AI_LOG.md
```

## 7. Build and run

You need a C compiler (gcc). On Windows, install MinGW-w64 through MSYS2.

```
gcc -Wall -Wextra -std=c11 -o upi main.c hashtable.c input.c actions.c report.c
./upi          # on Windows PowerShell: .\upi.exe
```

Tip: choose **8** first to load 8 demo accounts (this triggers one rehash from 8 to 16 buckets), then **6** to see the chains.

### Menu

```
1. Register new UPI ID        5. Delete UPI ID
2. Look up a UPI ID           6. Display table (buckets and chains)
3. Pay (UPI ID -> UPI ID)     7. Table statistics
4. Update mobile number       8. Load demo data
                              0. Exit
```

## 8. Sample run

Bucket numbers can differ between operating systems, because the size of `unsigned long` differs (32-bit on Windows, 64-bit on Linux). The structure is the same.

```
Enter choice: 8
  Loaded 8 demo accounts.
Enter choice: 6
  [ 0] -
  [ 1] aman@okaxis -> rahul.k@ybl
  [ 2] sneha@upi
  [ 3] -
  [ 4] vikram@axl
  [ 5] anisha@oksbi -> kiran@okhdfcbank -> meera-r@ibl
  ...
Enter choice: 2
UPI ID to look up: aman@okaxis
  UPI ID  : aman@okaxis
  Name    : Aman Kumar
  Phone   : 9876543210
  Balance : Rs. 5000.00
  [bucket 1, found after 1 comparison]
Enter choice: 3
Sender UPI ID  : aman@okaxis
Receiver UPI ID: anisha@oksbi
  Paying anisha (phone ending 6780)
Amount (Rs.): 500
  Paid Rs. 500.00 from aman@okaxis to anisha@oksbi.
  Your new balance: Rs. 4500.00
Enter choice: 7
  Accounts       : 8
  Buckets        : 16 (empty: 11)
  Load factor    : 0.50 (rehash above 0.75)
  Longest chain  : 3
```

_Add your own screenshots here._

## 9. Web visualiser

The `docs/` folder holds a browser version of the same hash table with chaining, used only to **visualise** the structure in the demo. It draws every bucket and its chain, highlights a looked-up ID, and shows when a rehash happens. The hash table in `app.js` is also hand-written (no `Map`, `Object` or `Set`). The graded program is the C code above.

## 10. AI usage

AI tools were used as a pair programmer, as the assignment allows. The tool used, the key prompts, and what the team changed or fixed itself are recorded in [AI_LOG.md](AI_LOG.md). Every member can explain every line of the code.

## 11. Possible extensions

- Transaction history per account, stored as a linked list
- A UPI PIN stored as a hash
- Saving and loading the table from a file
- A second hash function (for example FNV-1a) with a collision comparison
