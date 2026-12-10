/*
 * MODULE: IN-MEMORY POSTGRESQL / SUPABASE ADAPTER (FOR TESTING)
 *
 * RESPONSIBILITY:
 * Emulates Supabase PostgREST tables and transactional PL/pgSQL RPCs
 * in memory so C unit tests and integration tests can verify all business
 * logic, RBAC, concurrency, and error handling offline.
 *
 * MAIN FUNCTIONS:
 * memory_db_init(), memory_db_transport(), memory_db_set_fail_mode()
 */
#ifndef BACKEND_ADAPTERS_MEMORY_DB_ADAPTER_H
#define BACKEND_ADAPTERS_MEMORY_DB_ADAPTER_H

#include "backend/core/common/types.h"
#include <stddef.h>

typedef struct {
    char id[24];
    char user_id[24];
    char invited_by[24];
    char code_hash[160];
    char role[16];
    char status[16];
    int64_t created_at;
    int64_t accepted_at;
} MemoryInvitation;

typedef struct {
    User             users[256];
    int              user_count;
    int              seq_user;
    MemoryInvitation invitations[256];
    int              invitation_count;
    int              seq_inv;
    Product          products[512];
    int              product_count;
    Order            orders[512];
    int              order_count;
    int              seq_order;
    OrderItem        items[2048];
    int              item_count;
    Movement         moves[1024];
    int              move_count;
    int              seq_move;
    int              force_db_failure;
} MemoryDatabase;

void memory_db_init(MemoryDatabase *mdb);
void memory_db_set_fail_mode(MemoryDatabase *mdb, int fail);
int  memory_db_transport(const char *method,
                         const char *path,
                         const char *body,
                         int *http_status_out,
                         char *resp_out,
                         size_t resp_cap,
                         void *user_data);

#endif
