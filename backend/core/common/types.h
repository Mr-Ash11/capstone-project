/*
 * MODULE: DOMAIN TYPES & CONSTANTS
 *
 * RESPONSIBILITY:
 * Defines all shared business entities, limits, and data structures
 * preserved from the original STOCKROOM specification.
 */
#ifndef BACKEND_CORE_TYPES_H
#define BACKEND_CORE_TYPES_H

#include <stdint.h>

#define MAX_QUANTITY       1000000000LL
#define MAX_PRODUCT_VALUE  9000000000000LL    /* quantity * price_cents upper limit */
#define MAX_ORDER_TOTAL    9000000000000000LL
#define LOW_STOCK_LIMIT    5
#define RECOVERY_LOCK_SECS 900LL
#define SESSION_TTL_SECS   43200LL            /* 12 hours */
#define MAX_SALE_LINES     20

#define MAX_LIST_USERS     256
#define MAX_LIST_PRODUCTS  512
#define MAX_LIST_ORDERS    512
#define MAX_LIST_ITEMS     2048
#define MAX_LIST_MOVES     1024

typedef struct {
    char id[24];
    char name[84];
    char identity[116];
    char password_hash[160];
    char role[16];          /* admin / manager / staff */
    char status[16];        /* pending / active / disabled / invited */
    int  question;          /* 0-4, or -1 for invited */
    char answer_hash[160];
    int  password_fails;
    int  answer_fails;
    int64_t lock_until;
    char recovery_token_hash[80];
    int64_t recovery_expires_at;
    int  token_version;
    unsigned permission_grants; /* Optional grants within the account's current role. */
    int64_t created_at;
    int64_t updated_at;
} User;

typedef struct {
    char id[68];
    char name[84];
    char category[64];
    int64_t quantity;
    int64_t price_cents;
    int  active;
    int64_t created_at;
    int64_t updated_at;
} Product;

typedef struct {
    char id[24];
    char status[16];        /* draft / completed / cancelled */
    char user_id[24];
    int64_t created_at;
    int64_t total_cents;
    int64_t completed_at;
} Order;

typedef struct {
    char order_id[24];
    char product_id[68];
    char product_name[84];
    int64_t quantity;
    int64_t price_cents;
} OrderItem;

typedef struct {
    char id[24];
    char product_id[68];
    int64_t delta;
    char type[16];          /* receipt / adjustment / sale */
    char user_id[24];
    char order_id[24];
    char note[204];
    int64_t after_quantity;
    int64_t created_at;
} Movement;

typedef struct {
    char user_id[24];
    char name[84];
    char identity[116];
    char role[16];
    int  token_version;
    unsigned permission_grants;
    int64_t issued_at;
    int64_t expires_at;
} AuthSession;

#endif
