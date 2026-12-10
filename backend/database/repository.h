/*
 * MODULE: DATABASE REPOSITORY INTERFACE
 *
 * RESPONSIBILITY:
 * Provides typed CRUD and transactional RPC operations against the shared
 * Supabase PostgreSQL database. Contains zero business decisions.
 *
 * MAIN FUNCTIONS:
 * repo_user_*(), repo_product_*(), repo_stock_*(), repo_order_*(), repo_movement_*()
 */
#ifndef BACKEND_DATABASE_REPOSITORY_H
#define BACKEND_DATABASE_REPOSITORY_H

#include "backend/database/database_types.h"

/* Users & Auth */
int repo_has_admin(int *has_admin_out);
int repo_user_find_by_identity(const char *identity, User *out, int *found_out);
int repo_user_find_by_id(const char *id, User *out, int *found_out);
int repo_user_list_all(UserList *out);
int repo_user_create(const char *name, const char *identity, const char *password_hash,
                     const char *role, const char *status, int question,
                     const char *answer_hash, int64_t now_unix, User *created_out);
int repo_user_update_login_state(const char *user_id, int password_fails, int64_t now_unix);
int repo_user_update_recovery_state(const char *user_id, int answer_fails, int64_t lock_until,
                                    const char *recovery_token_hash, int64_t recovery_expires_at,
                                    int64_t now_unix);
int repo_user_reset_password(const char *user_id, const char *password_hash, int new_token_version,
                             int64_t now_unix);
int repo_user_set_access(const char *user_id, const char *expected_role, const char *new_role,
                         unsigned grants, int64_t now, int *matched_out);
int repo_user_update_account_fields(const char *user_id, const char *name, const char *role,
                                    const char *status, int password_fails, int answer_fails,
                                    int64_t lock_until, int64_t now_unix);
int repo_invitation_create(const char *name, const char *identity, const char *code_hash,
                           const char *role, const char *invited_by, int64_t now_unix,
                           DbRpcOutcome *outcome);
int repo_invitation_accept(const char *user_id, const char *password_hash, int question,
                           const char *answer_hash, int64_t now_unix, DbRpcOutcome *outcome);
int repo_audit_log(const char *identity, const char *event_type, int64_t now_unix);

/* Products */
int repo_product_list_active(ProductList *out);
int repo_product_find_by_id(const char *id, Product *out, int *found_out);
int repo_adjustment_requests(const char *requester, StockAdjustmentRequestList *out);
int repo_adjustment_request_create(const StockAdjustmentRequest *request, int *status);
int repo_adjustment_request_review(int64_t id, const char *reviewer, int approve,
                                   int64_t now, DbRpcOutcome *out);
int repo_product_create(const char *id, const char *name, const char *category,
                        int64_t price_cents, int64_t quantity, const char *user_id,
                        int64_t now_unix, DbRpcOutcome *outcome);
int repo_product_update(const char *id, const char *name, const char *category,
                        int64_t price_cents, int64_t now_unix);
int repo_product_delete(const char *id, int64_t now_unix, DbRpcOutcome *outcome);

/* Inventory */
int repo_stock_receive(const char *product_id, int64_t amount, const char *user_id,
                       const char *note, int64_t now_unix, DbRpcOutcome *outcome);
int repo_stock_adjust(const char *product_id, int64_t new_quantity, const char *user_id,
                      const char *note, int64_t now_unix, DbRpcOutcome *outcome);

/* Orders & Sales */
int repo_order_create_draft(const char *user_id, const char *items_json_array,
                            int64_t now_unix, DbRpcOutcome *outcome);
int repo_order_complete(const char *order_id, const char *actor_id, const char *actor_role,
                        int64_t now_unix, DbRpcOutcome *outcome);
int repo_order_cancel(const char *order_id, const char *actor_id, const char *actor_role,
                      DbRpcOutcome *outcome);
int repo_order_list(const char *filter_user_id, OrderList *out);
int repo_order_items_list(const char *filter_order_id, OrderItemList *out);

/* Stock Movements */
int repo_movement_list(const char *filter_user_id, MovementList *out);
int repo_movement_find_by_id(const char *id, Movement *out, int *found_out);
int repo_movement_update_note(const char *id, const char *note);

#endif
