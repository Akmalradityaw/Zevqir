#include "vm.h"
#include "../runtime/http.h"
#include <stdio.h>

static void emit(Chunk *chunk, uint8_t byte) {
    if (chunk->count < (int)sizeof(chunk->code)) {
        chunk->code[chunk->count++] = byte;
    }
}

int vm_run_app(const ZevqirProgram *app) {
    Chunk chunk = {0};

    emit(&chunk, OP_SET_PORT);
    for (size_t i = 0; i < app->route_count; i++) {
        emit(&chunk, OP_ADD_ROUTE);
        emit(&chunk, (uint8_t)i);
    }
    emit(&chunk, OP_START_SERVER);
    emit(&chunk, OP_HALT);

    int ip = 0;
    int port = 8080;
    int registered = 0;

    for (;;) {
        uint8_t op = chunk.code[ip++];
        switch (op) {
            case OP_SET_PORT:
                port = app->port;
                break;

            case OP_ADD_ROUTE: {
                int idx = chunk.code[ip++];
                printf("[VM] Route terdaftar: %s\n", app->routes[idx].path);
                registered++;
                break;
            }

            case OP_START_SERVER:
                printf("[VM] Menjalankan %d route di port %d\n", registered, port);
                return start_http_server(app->port);

            case OP_HALT:
                return 0;

            default:
                fprintf(stderr, "[VM] Opcode tidak dikenal: %d\n", op);
                return 1;
        }
    }
}
