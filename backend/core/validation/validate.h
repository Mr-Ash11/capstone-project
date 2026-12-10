/*
 * MODULE: INPUT VALIDATION
 *
 * RESPONSIBILITY:
 * Preserves and enforces all domain validation rules identically for both
 * Cloudflare C/WASM API requests and Native C Terminal inputs.
 *
 * MAIN FUNCTIONS:
 * validate_label(), validate_identity(), validate_password(),
 * validate_integer(), validate_money(), validate_answer(), validate_product_id()
 */
#ifndef BACKEND_VALIDATION_VALIDATE_H
#define BACKEND_VALIDATION_VALIDATE_H

#include <stddef.h>
#include <stdint.h>

int validate_label(const char *value, size_t maximum);
int validate_identity(const char *input, char *output, size_t capacity);
int validate_password(const char *password);
int validate_integer(const char *value, int64_t maximum, int64_t *output);
int validate_money(const char *value, int64_t *cents);
int validate_answer(const char *input, char *output, size_t capacity);
int validate_product_id(const char *id);
int validate_staff_or_manager_role(const char *role);

#endif
