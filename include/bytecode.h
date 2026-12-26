#ifndef ZEVQIR_BYTECODE_H
#define ZEVQIR_BYTECODE_H

#include <stddef.h>
#include <stdint.h>
#include "ast.h"
#include "diag.h"
#include "value.h"

#define ZEVQIR_ZBC_MAGIC       "ZVBC"
#define ZEVQIR_ZBC_VERSION     1
#define ZEVQIR_ZBC_MAX_CODE    (32U * 1024U * 1024U)
#define ZEVQIR_ZBC_HEADER_SIZE 28U

typedef enum {
    OP_CONST = 0,
    OP_NULL,
    OP_TRUE,
    OP_FALSE,
    OP_POP,
    OP_DUP,
    OP_GET_LOCAL,
    OP_SET_LOCAL,
    OP_GET_UPVAL,
    OP_SET_UPVAL,
    OP_CLOSE_UPVAL,
    OP_DEF_GLOBAL,
    OP_GET_GLOBAL,
    OP_SET_GLOBAL,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_MOD,
    OP_NEG,
    OP_NOT,
    OP_EQ,
    OP_NE,
    OP_LT,
    OP_LE,
    OP_GT,
    OP_GE,
    OP_JUMP,
    OP_JUMP_IF_FALSE,
    OP_LOOP,
    OP_CLOSURE,
    OP_CALL,
    OP_CALL_NAME,
    OP_RETURN,
    OP_ARRAY,
    OP_MAP,
    OP_INDEX_GET,
    OP_INDEX_SET,
    OP_TRY_PUSH,
    OP_TRY_POP,
    OP_THROW,
    OP_PRINT,
    OP_PRINTLN,
    OP_HALT
} BcOpCode;

typedef struct {
    uint32_t ip_end;
    uint16_t line;
    uint16_t file_idx;
} BcLineRun;

typedef struct {
    uint8_t is_local;
    uint8_t index;
} BcUpvalDesc;

typedef struct BcFunc {
    char *name;
    uint8_t arity;
    uint8_t upval_count;
    BcUpvalDesc *upvals;
    uint8_t *code;
    size_t code_len;
    size_t code_cap;
    BcLineRun *lines;
    size_t line_len;
    size_t line_cap;
} BcFunc;

typedef struct {
    ZValue *consts;
    size_t const_len;
    size_t const_cap;
    BcFunc *funcs;
    size_t func_len;
    size_t func_cap;
    char **files;
    size_t file_len;
    size_t file_cap;
    /* Convenience pointers mirroring funcs[0] (top-level script) */
    uint8_t *code;
    size_t code_len;
} BcChunk;

void bc_chunk_free(BcChunk *c);
int bc_add_file(BcChunk *c, const char *path);
int bc_add_const(BcChunk *c, ZValue v);
int bc_emit_u8(BcFunc *f, uint8_t b, int line, uint16_t file_idx);
int bc_emit_u16(BcFunc *f, uint16_t v, int line, uint16_t file_idx);
void bc_patch_u16(BcFunc *f, size_t pos, uint16_t v);
int bc_line_for_ip(const BcChunk *c, const BcFunc *f, size_t ip, const char **out_file);

int bc_compile_program(const AstProgram *prog, BcChunk *out, Diagnostic *err);
int bc_compile_program_file(const AstProgram *prog, const char *file, BcChunk *out, Diagnostic *err);

int bc_write_file(const BcChunk *c, const char *path, Diagnostic *err);
int bc_read_file(const char *path, BcChunk *out, Diagnostic *err);
int bc_is_zbc_file(const char *path);

int vm_exec(const BcChunk *chunk, Diagnostic *err);

#endif /* ZEVQIR_BYTECODE_H */
