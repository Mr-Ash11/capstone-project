/*
 * MODULE: DEVELOPMENT EXECUTION TRACING
 *
 * RESPONSIBILITY:
 * Records real execution metadata (request ID, timestamp, module, function,
 * validation outcomes, repository call, SQL tables, result, DB effect)
 * for local university demonstration and debugging without logging secrets.
 *
 * MAIN FUNCTIONS:
 * trace_init(), trace_set_meta(), trace_add_validation(), trace_finish(), trace_to_json()
 */
#ifndef BACKEND_CORE_TRACE_H
#define BACKEND_CORE_TRACE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char field[48];
    int  passed;
} TraceCheck;

typedef struct {
    int enabled;
    char request_id[40];
    int64_t timestamp;
    char endpoint[96];
    char module[96];
    char function_name[64];
    TraceCheck checks[12];
    int check_count;
    char repository_fn[64];
    char tables[128];
    char result_status[16];
    char db_effect[256];
} ExecutionTrace;

void trace_init(ExecutionTrace *t, int enabled, const char *endpoint);
void trace_set_meta(ExecutionTrace *t, const char *module, const char *function_name,
                    const char *repository_fn, const char *tables);
void trace_add_validation(ExecutionTrace *t, const char *field, int passed);
void trace_finish(ExecutionTrace *t, int ok, const char *db_effect);
void trace_to_json(const ExecutionTrace *t, char *out, size_t cap);

#endif
