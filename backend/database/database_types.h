/*
 * MODULE: DATABASE QUERY & RESULT TYPES
 *
 * RESPONSIBILITY:
 * Defines list containers and RPC result structs exchanged between
 * backend/database/repository.c and backend/core/ business modules.
 */
#ifndef BACKEND_DATABASE_TYPES_H
#define BACKEND_DATABASE_TYPES_H

#include "backend/core/common/types.h"

typedef struct {
    User items[MAX_LIST_USERS];
    int  count;
} UserList;

typedef struct {
    Product items[MAX_LIST_PRODUCTS];
    int     count;
} ProductList;

typedef struct {
    Order items[MAX_LIST_ORDERS];
    int   count;
} OrderList;

typedef struct {
    OrderItem items[MAX_LIST_ITEMS];
    int       count;
} OrderItemList;

typedef struct {
    Movement items[MAX_LIST_MOVES];
    int      count;
} MovementList;

typedef struct {
    int     ok;
    char    id[68];
    char    secondary_id[68];
    int64_t number_val;
    int64_t extra_val;
    char    error[200];
} DbRpcOutcome;

#endif
