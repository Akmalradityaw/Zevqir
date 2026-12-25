#ifndef VM_H
#define VM_H

#include "../compiler/parser.h"
#include <stdint.h>

typedef enum {
    OP_SET_PORT,
    OP_ADD_ROUTE,
    OP_START_SERVER,
    OP_HALT
} OpCode;

typedef struct {
    uint8_t code[256];
    int count;
} Chunk;

int vm_run_app(const ZevqirProgram *program);

#endif
