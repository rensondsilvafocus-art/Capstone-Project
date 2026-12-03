/*
 * UPI ID Directory - Capstone AAT (1BAI303 DSA)
 * Data structure : Hash table with separate chaining (written from scratch)
 * Key            : UPI ID, e.g. aman@okaxis (stored in lowercase)
 * Application    : Register / look up / pay / delete UPI IDs, like a PSP's directory
 *
 * No STL / library containers are used. Only <string.h> helpers for plain
 * char-array handling.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define INIT_CAP   8        /* starting number of buckets            */
#define MAX_LOAD   0.75     /* rehash when size/capacity exceeds this */
#define ID_LEN     50
#define NAME_LEN   50
#define PHONE_LEN  10

/* ---------- Node of a chain (one registered account) ---------- */
typedef struct Account {
    char   upi[ID_LEN];
    char   name[NAME_LEN];
    char   phone[PHONE_LEN + 1];
    double balance;
    struct Account *next;       /* next node in the same bucket */
} Account;

/* ---------- The hash table ---------- */
typedef struct {
    Account **buckets;          /* array of chain heads */
    int capacity;
    int size;
} HashTable;

/* ======================================================================
 *  Hash table core
 * ====================================================================== */

/* djb2 string hash. O(L) where L = length of the key. */
static unsigned long hash_str(const char *s) {
    unsigned long h = 5381;
    while (*s) {
        h = ((h << 5) + h) + (unsigned char)*s;   /* h * 33 + c */
        s++;
    }
    return h;
}

static int bucket_index(const char *key, int capacity) {
    return (int)(hash_str(key) % (unsigned long)capacity);
}

static int ht_init(HashTable *t, int capacity) {
    t->buckets = (Account **)calloc((size_t)capacity, sizeof(Account *));
    if (!t->buckets) return 0;
    t->capacity = capacity;
    t->size = 0;
    return 1;
}

/* Search. Average O(1), worst case O(n). *steps = nodes compared. */
static Account *ht_search(const HashTable *t, const char *key, int *steps) {
    int comparisons = 0;
    Account *cur = t->buckets[bucket_index(key, t->capacity)];
    while (cur) {
        comparisons++;
        if (strcmp(cur->upi, key) == 0) {
            if (steps) *steps = comparisons;
            return cur;
        }
        cur = cur->next;
    }
    if (steps) *steps = comparisons;
    return NULL;
}

/* Rehash into a table twice as large. O(n). Nodes are relinked, not copied. */
static int ht_rehash(HashTable *t) {
    int new_cap = t->capacity * 2;
    Account **nb = (Account **)calloc((size_t)new_cap, sizeof(Account *));
    if (!nb) return 0;

    for (int i = 0; i < t->capacity; i++) {
        Account *cur = t->buckets[i];
        while (cur) {
            Account *next = cur->next;              /* save before relinking */
            int idx = bucket_index(cur->upi, new_cap);
            cur->next = nb[idx];                    /* push at head of new chain */
            nb[idx] = cur;
            cur = next;
        }
    }
    free(t->buckets);
    t->buckets = nb;
    t->capacity = new_cap;
    return 1;
}

/* Insert. Average O(1) (amortised, because of rehash).
 * Returns: 1 ok, 0 duplicate, -1 out of memory. */
static int ht_insert(HashTable *t, const char *upi, const char *name,
                     const char *phone, double balance) {
    if (ht_search(t, upi, NULL)) return 0;          /* duplicate */

    if ((double)(t->size + 1) / t->capacity > MAX_LOAD) {
        if (!ht_rehash(t)) return -1;
    }

    Account *n = (Account *)malloc(sizeof(Account));
    if (!n) return -1;
    strncpy(n->upi, upi, ID_LEN - 1);     n->upi[ID_LEN - 1] = '\0';
    strncpy(n->name, name, NAME_LEN - 1); n->name[NAME_LEN - 1] = '\0';
    strncpy(n->phone, phone, PHONE_LEN);  n->phone[PHONE_LEN] = '\0';
    n->balance = balance;

    int idx = bucket_index(upi, t->capacity);
    n->next = t->buckets[idx];                      /* insert at head: O(1) */
    t->buckets[idx] = n;
    t->size++;
    return 1;
}

/* Delete. Average O(1). Returns 1 if removed, 0 if not found. */
static int ht_delete(HashTable *t, const char *key) {
    int idx = bucket_index(key, t->capacity);
    Account *cur = t->buckets[idx], *prev = NULL;
    while (cur) {
        if (strcmp(cur->upi, key) == 0) {
            if (prev) prev->next = cur->next;       /* unlink from middle/end */
            else      t->buckets[idx] = cur->next;  /* unlink head */
            free(cur);
            t->size--;
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}

static void ht_free(HashTable *t) {
    for (int i = 0; i < t->capacity; i++) {
        Account *cur = t->buckets[i];
        while (cur) {
            Account *next = cur->next;
            free(cur);
            cur = next;
        }
    }
    free(t->buckets);
    t->buckets = NULL;
    t->size = t->capacity = 0;
}

/* ======================================================================
 *  Input helpers and validation
 * ====================================================================== */

static void read_line(const char *prompt, char *buf, int len) {
    printf("%s", prompt);
    if (!fgets(buf, len, stdin)) { buf[0] = '\0'; return; }
    size_t n = strlen(buf);
    if (n > 0 && buf[n - 1] == '\n') {
        buf[n - 1] = '\0';
    } else {                                    /* line was longer than buffer: flush */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
}

static void trim(char *s) {
    size_t len = strlen(s), start = 0;
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    while (s[start] && isspace((unsigned char)s[start])) start++;
    if (start) memmove(s, s + start, strlen(s + start) + 1);
}

static void to_lower(char *s) {
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

/* Valid format: handle@bank
 * handle: 3+ chars of letters, digits, '.', '_', '-'
 * bank  : 2+ letters only                                                  */
static int valid_upi(const char *s, char *err, size_t errsz) {
    size_t len = strlen(s);
    const char *at = strchr(s, '@');
    if (len < 6 || len >= ID_LEN) { snprintf(err, errsz, "UPI ID must be 6-%d characters.", ID_LEN - 1); return 0; }
    if (!at || strchr(at + 1, '@')) { snprintf(err, errsz, "UPI ID must contain exactly one '@' (e.g. name@okaxis)."); return 0; }
    size_t handle_len = (size_t)(at - s), bank_len = len - handle_len - 1;
    if (handle_len < 3) { snprintf(err, errsz, "Part before '@' must be at least 3 characters."); return 0; }
    if (bank_len < 2)   { snprintf(err, errsz, "Bank handle after '@' must be at least 2 letters."); return 0; }
    for (size_t i = 0; i < handle_len; i++) {
        char c = s[i];
        if (!(isalnum((unsigned char)c) || c == '.' || c == '_' || c == '-')) {
            snprintf(err, errsz, "Only letters, digits, '.', '_' and '-' are allowed before '@'.");
            return 0;
        }
    }
    for (const char *p = at + 1; *p; p++) {
        if (!isalpha((unsigned char)*p)) { snprintf(err, errsz, "Bank handle must contain letters only."); return 0; }
    }
    return 1;
}

static int valid_phone(const char *s) {
    if (strlen(s) != PHONE_LEN) return 0;
    if (s[0] < '6' || s[0] > '9') return 0;     /* Indian mobile numbers start with 6-9 */
    for (int i = 0; s[i]; i++) if (!isdigit((unsigned char)s[i])) return 0;
    return 1;
}

static int valid_name(const char *s) {
    if (s[0] == '\0') return 0;
    for (; *s; s++) if (!(isalpha((unsigned char)*s) || *s == ' ' || *s == '.')) return 0;
    return 1;
}

/* Reads a positive-or-zero amount. Returns 1 on success. */
static int read_amount(const char *prompt, double *out) {
    char buf[64], *end;
    read_line(prompt, buf, sizeof buf);
    trim(buf);
    if (buf[0] == '\0') return 0;
    double v = strtod(buf, &end);
    if (*end != '\0' || v < 0 || v > 1e9) return 0;
    *out = v;
    return 1;
}

static int read_menu_choice(void) {
    char buf[32], *end;
    read_line("Enter choice: ", buf, sizeof buf);
    long v = strtol(buf, &end, 10);
    if (end == buf || (*end != '\0' && *end != ' ')) return -1;
    return (int)v;
}

/* Reads and normalises (trim + lowercase) a UPI ID. Returns 1 if format valid. */
static int read_upi(const char *prompt, char *out, size_t outsz) {
    char buf[128], err[100];
    read_line(prompt, buf, sizeof buf);
    trim(buf);
    to_lower(buf);
    if (!valid_upi(buf, err, sizeof err)) { printf("  Invalid UPI ID: %s\n", err); return 0; }
    strncpy(out, buf, outsz - 1);
    out[outsz - 1] = '\0';
    return 1;
}

/* ======================================================================
 *  Menu actions
 * ====================================================================== */

static void print_account(const Account *a, int bucket, int steps) {
    printf("  UPI ID  : %s\n  Name    : %s\n  Phone   : %s\n  Balance : Rs. %.2f\n",
           a->upi, a->name, a->phone, a->balance);
    if (bucket >= 0)
        printf("  [bucket %d, found after %d comparison%s]\n", bucket, steps, steps == 1 ? "" : "s");
}

static void action_register(HashTable *t) {
    char upi[ID_LEN], name[NAME_LEN], phone[32];
    double bal;

    if (!read_upi("New UPI ID (e.g. aman@okaxis): ", upi, sizeof upi)) return;
    if (ht_search(t, upi, NULL)) { printf("  '%s' is already taken. Choose another.\n", upi); return; }

    read_line("Full name: ", name, sizeof name);
    trim(name);
    if (!valid_name(name)) { printf("  Invalid name (letters, spaces and '.' only).\n"); return; }

    read_line("Mobile number (10 digits): ", phone, sizeof phone);
    trim(phone);
    if (!valid_phone(phone)) { printf("  Invalid mobile number (10 digits, starting 6-9).\n"); return; }

    if (!read_amount("Opening balance (Rs.): ", &bal)) { printf("  Invalid amount.\n"); return; }

    int cap_before = t->capacity;
    int r = ht_insert(t, upi, name, phone, bal);
    if (r == 1) {
        printf("  Registered %s (bucket %d).\n", upi, bucket_index(upi, t->capacity));
        if (t->capacity != cap_before)
            printf("  Table was rehashed: %d -> %d buckets.\n", cap_before, t->capacity);
    } else if (r == 0) printf("  Duplicate UPI ID.\n");
    else printf("  Out of memory.\n");
}

static void action_lookup(HashTable *t) {
    char upi[ID_LEN];
    int steps;
    if (!read_upi("UPI ID to look up: ", upi, sizeof upi)) return;
    Account *a = ht_search(t, upi, &steps);
    if (a) print_account(a, bucket_index(upi, t->capacity), steps);
    else   printf("  No account found for '%s' (checked %d node%s).\n", upi, steps, steps == 1 ? "" : "s");
}

static void action_pay(HashTable *t) {
    char from[ID_LEN], to[ID_LEN];
    double amt;

    if (!read_upi("Sender UPI ID  : ", from, sizeof from)) return;
    Account *s = ht_search(t, from, NULL);
    if (!s) { printf("  Sender '%s' not found.\n", from); return; }

    if (!read_upi("Receiver UPI ID: ", to, sizeof to)) return;
    if (strcmp(from, to) == 0) { printf("  Cannot pay yourself.\n"); return; }
    Account *r = ht_search(t, to, NULL);
    if (!r) { printf("  Receiver '%s' not found. Payment cancelled.\n", to); return; }

    printf("  Paying %s (phone ending %s)\n", r->name, r->phone + 6);
    if (!read_amount("Amount (Rs.): ", &amt) || amt <= 0) { printf("  Invalid amount.\n"); return; }
    if (amt > s->balance) { printf("  Insufficient balance (available Rs. %.2f).\n", s->balance); return; }

    s->balance -= amt;
    r->balance += amt;
    printf("  Paid Rs. %.2f from %s to %s.\n  Your new balance: Rs. %.2f\n", amt, from, to, s->balance);
}

static void action_delete(HashTable *t) {
    char upi[ID_LEN], confirm[8];
    if (!read_upi("UPI ID to delete: ", upi, sizeof upi)) return;
    if (!ht_search(t, upi, NULL)) { printf("  '%s' not found.\n", upi); return; }
    read_line("  Type 'yes' to confirm deletion: ", confirm, sizeof confirm);
    trim(confirm); to_lower(confirm);
    if (strcmp(confirm, "yes") != 0) { printf("  Cancelled.\n"); return; }
    ht_delete(t, upi);
    printf("  Deleted %s.\n", upi);
}

static void action_update_phone(HashTable *t) {
    char upi[ID_LEN], phone[32];
    if (!read_upi("UPI ID to update: ", upi, sizeof upi)) return;
    Account *a = ht_search(t, upi, NULL);
    if (!a) { printf("  '%s' not found.\n", upi); return; }
    read_line("New mobile number: ", phone, sizeof phone);
    trim(phone);
    if (!valid_phone(phone)) { printf("  Invalid mobile number.\n"); return; }
    strncpy(a->phone, phone, PHONE_LEN);
    a->phone[PHONE_LEN] = '\0';
    printf("  Phone updated.\n");
}

/* Shows every bucket and its chain. O(capacity + n). */
static void action_display(const HashTable *t) {
    if (t->size == 0) { printf("  Table is empty.\n"); return; }
    for (int i = 0; i < t->capacity; i++) {
        printf("  [%2d] ", i);
        Account *cur = t->buckets[i];
        if (!cur) { printf("-\n"); continue; }
        while (cur) {
            printf("%s", cur->upi);
            if (cur->next) printf(" -> ");
            cur = cur->next;
        }
        printf("\n");
    }
}

static void action_stats(const HashTable *t) {
    int empty = 0, longest = 0;
    for (int i = 0; i < t->capacity; i++) {
        int len = 0;
        for (Account *c = t->buckets[i]; c; c = c->next) len++;
        if (len == 0) empty++;
        if (len > longest) longest = len;
    }
    printf("  Accounts       : %d\n", t->size);
    printf("  Buckets        : %d (empty: %d)\n", t->capacity, empty);
    printf("  Load factor    : %.2f (rehash above %.2f)\n", (double)t->size / t->capacity, MAX_LOAD);
    printf("  Longest chain  : %d\n", longest);
}

static void seed_demo(HashTable *t) {
    const char *ids[]    = {"aman@okaxis", "tanisha@oksbi", "rahul.k@ybl", "priya_s@paytm",
                            "kiran@okhdfcbank", "meera-r@ibl", "vikram@axl", "sneha@upi"};
    const char *names[]  = {"Aman Kumar", "Tanisha", "Rahul K", "Priya S",
                            "Kiran", "Meera R", "Vikram", "Sneha"};
    const char *phones[] = {"9876543210", "9123456780", "9988776655", "8899001122",
                            "7000111222", "9000011111", "6001234567", "9345678901"};
    int added = 0;
    for (int i = 0; i < 8; i++)
        if (ht_insert(t, ids[i], names[i], phones[i], 5000.0 + 1000.0 * i) == 1) added++;
    printf("  Loaded %d demo accounts.\n", added);
}

static void print_menu(void) {
    printf("\n===== UPI ID DIRECTORY (hash table with chaining) =====\n"
           " 1. Register new UPI ID\n"
           " 2. Look up a UPI ID\n"
           " 3. Pay (UPI ID -> UPI ID)\n"
           " 4. Update mobile number\n"
           " 5. Delete UPI ID\n"
           " 6. Display table (buckets and chains)\n"
           " 7. Table statistics\n"
           " 8. Load demo data\n"
           " 0. Exit\n"
           "=======================================================\n");
}

int main(void) {
    HashTable table;
    if (!ht_init(&table, INIT_CAP)) { fprintf(stderr, "Out of memory.\n"); return 1; }

    for (;;) {
        print_menu();
        switch (read_menu_choice()) {
            case 1: action_register(&table);     break;
            case 2: action_lookup(&table);       break;
            case 3: action_pay(&table);          break;
            case 4: action_update_phone(&table); break;
            case 5: action_delete(&table);       break;
            case 6: action_display(&table);      break;
            case 7: action_stats(&table);        break;
            case 8: seed_demo(&table);           break;
            case 0: ht_free(&table); printf("Goodbye.\n"); return 0;
            default: printf("  Invalid choice. Enter a number from the menu.\n");
        }
    }
}