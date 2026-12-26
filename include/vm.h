#ifndef ZEVQIR_VM_H
#define ZEVQIR_VM_H

#include <stddef.h>
#include <stdint.h>
#include "ast.h"
#include "diag.h"
#include "value.h"

#define ZEVQIR_ZBC_MAGIC "ZVBC"
#define ZEVQIR_ZBC_VERSION 1

typedef enum {
    OP_CONST = 0,
    OP_POP,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_MOD,
    OP_NEG,
    OP_NOT,
    OP_EQ,
    OP_LT,
    OP_GT,
    OP_PRINT,
    OP_PRINTLN,
    OP_HALT
} BcOpCode;

typedef struct {
    uint8_t *code;
    size_t code_len;
    size_t code_cap;
    ZValue *consts;
    size_t const_len;
    size_t const_cap;
} BcChunk;

void bc_chunk_free(BcChunk *c);
int bc_compile_program(const AstProgram *prog, BcChunk *out, Diagnostic *err);
int vm_exec(const BcChunk *chunk, Diagnostic *err);

#endif /* ZEVQIR_VM_H */
