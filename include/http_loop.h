#ifndef ZEVQIR_HTTP_LOOP_H
#define ZEVQIR_HTTP_LOOP_H

#include <stddef.h>
#include "http.h"

typedef enum {
    CONN_READING = 0,
    CONN_WRITING,
    CONN_CLOSED
} ConnPhase;

typedef struct {
    volatile int *stop_flag;
    int port;
    size_t max_conns;
    int idle_timeout_ms;
} HttpLoopConfig;

int http_loop_run(EvalContext *ctx, const HttpServerState *srv,
                  const HttpLoopConfig *cfg, Diagnostic *err);

#endif /* ZEVQIR_HTTP_LOOP_H */
