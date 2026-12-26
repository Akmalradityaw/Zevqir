#include "vm.h"
#include "array.h"
#include "builtins.h"
#include "closure.h"
#include "eval.h"
#include "map.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VM_MAX_STACK  2048
#define VM_MAX_FRAMES 512
#define VM_MAX_TRY    128

typedef struct {
    const BcFunc *func;
    ZClosure *closure;
    size_t ip;
    int base;
    ZCell *local_cells[256];
} VmFrame;

typedef struct {
    int frame_idx;
    size_t catch_ip;
    int sp;
} VmTry;

static uint16_t read_u16(const BcFunc *f, size_t *ip) {
    uint16_t v = (uint16_t)f->code[*ip] | ((uint16_t)f->code[*ip + 1] << 8);
    *ip += 2;
    return v;
}

static void frame_release_cells(VmFrame *fr, int from_slot) {
    for (int i = from_slot; i < 256; i++) {
        if (fr->local_cells[i]) { zcell_release(fr->local_cells[i]); fr->local_cells[i] = NULL; }
    }
}

static ZValue vm_err_map(const char *kind, const char *msg, int line) {
    ZMap *m = map_new();
    map_set(m, "kind", value_string_cstr(kind));
    map_set(m, "message", value_string_cstr(msg));
    map_set(m, "line", value_int(line));
    return value_map(m);
}

static int vm_binop(uint8_t op, const ZValue *l, const ZValue *r, ZValue *out, Diagnostic *err, const char *file, int line) {
    if (op == OP_EQ) { *out = value_bool(value_equals(l, r)); return 0; }
    if (op == OP_NE) { *out = value_bool(!value_equals(l, r)); return 0; }
    if (op == OP_ADD && l->kind == TYPE_STRING && r->kind == TYPE_STRING) {
        size_t n = l->as.str->len + r->as.str->len;
        char *b = malloc(n + 1);
        if (!b) return -1;
        memcpy(b, l->as.str->data, l->as.str->len);
        memcpy(b + l->as.str->len, r->as.str->data, r->as.str->len);
        b[n] = '\0'; *out = value_string(b, n); free(b); return 0;
    }
    if (l->kind == TYPE_INT && r->kind == TYPE_INT) {
        int64_t a = l->as.int_val, b = r->as.int_val;
        switch (op) {
            case OP_ADD: *out = value_int(a + b); return 0;
            case OP_SUB: *out = value_int(a - b); return 0;
            case OP_MUL: *out = value_int(a * b); return 0;
            case OP_DIV: if (b == 0) { diag_set(err, DIAG_RUNTIME, file, line, 0, "division by zero"); return -1; } *out = value_int(a / b); return 0;
            case OP_MOD: if (b == 0) { diag_set(err, DIAG_RUNTIME, file, line, 0, "division by zero"); return -1; } *out = value_int(a % b); return 0;
            case OP_LT: *out = value_bool(a < b); return 0;
            case OP_LE: *out = value_bool(a <= b); return 0;
            case OP_GT: *out = value_bool(a > b); return 0;
            case OP_GE: *out = value_bool(a >= b); return 0;
            default: break;
        }
    }
    if ((l->kind == TYPE_INT || l->kind == TYPE_FLOAT) && (r->kind == TYPE_INT || r->kind == TYPE_FLOAT)) {
        double a = (l->kind == TYPE_FLOAT) ? l->as.float_val : (double)l->as.int_val;
        double b = (r->kind == TYPE_FLOAT) ? r->as.float_val : (double)r->as.int_val;
        switch (op) {
            case OP_ADD: *out = value_float(a + b); return 0;
            case OP_SUB: *out = value_float(a - b); return 0;
            case OP_MUL: *out = value_float(a * b); return 0;
            case OP_DIV: if (b == 0.0) { diag_set(err, DIAG_RUNTIME, file, line, 0, "division by zero"); return -1; } *out = value_float(a / b); return 0;
            case OP_LT: *out = value_bool(a < b); return 0;
            case OP_LE: *out = value_bool(a <= b); return 0;
            case OP_GT: *out = value_bool(a > b); return 0;
            case OP_GE: *out = value_bool(a >= b); return 0;
            default: break;
        }
    }
    diag_set(err, DIAG_TYPE, file, line, 0, "incompatible operand types in VM");
    return -1;
}

static int vm_unwind(VmFrame *frames, int *fc, VmTry *tries, int *tc,
                     ZValue *stack, int *sp, ZValue exc, Diagnostic *err,
                     const BcChunk *c, const char *file, int line) {
    if (*tc > 0) {
        VmTry t = tries[--(*tc)];
        while (*fc - 1 > t.frame_idx) {
            VmFrame *fr = &frames[--(*fc)];
            frame_release_cells(fr, 0);
            zclosure_release(fr->closure);
        }
        while (*sp > t.sp) value_free(&stack[--(*sp)]);
        stack[(*sp)++] = exc;
        frames[t.frame_idx].ip = t.catch_ip;
        return 0;
    }
    if (exc.kind == TYPE_MAP && exc.as.map) {
        ZValue msg = value_null();
        map_get(exc.as.map, "message", &msg);
        diag_set(err, DIAG_RUNTIME, file, line, 0, "%s", (msg.kind == TYPE_STRING && msg.as.str) ? msg.as.str->data : "uncaught exception");
        value_free(&msg);
    } else {
        char *s = value_to_cstr(&exc);
        diag_set(err, DIAG_RUNTIME, file, line, 0, "%s", s ? s : "uncaught exception");
        free(s);
    }
    value_free(&exc);
    (void)c;
    return -1;
}

int vm_exec(const BcChunk *c, Diagnostic *err) {
    if (!c || c->func_len == 0) { diag_set(err, DIAG_RUNTIME, "<vm>", 0, 0, "empty bytecode chunk"); return -1; }
    ZValue *stack = calloc(VM_MAX_STACK, sizeof(ZValue));
    VmFrame *frames = calloc(VM_MAX_FRAMES, sizeof(VmFrame));
    VmTry tries[VM_MAX_TRY];
    ZMap *globals = map_new();
    EvalContext bctx;
    eval_ctx_init(&bctx, c->file_len > 0 ? c->files[0] : "<zbc>");
    int sp = 0, fc = 1, tc = 0, rc = 0;
    if (!stack || !frames || !globals) { rc = -1; goto cleanup; }

    frames[0].func = &c->funcs[0];
    frames[0].closure = NULL;
    frames[0].ip = 0;
    frames[0].base = 0;

    while (fc > 0) {
        VmFrame *fr = &frames[fc - 1];
        const BcFunc *f = fr->func;
        if (fr->ip >= f->code_len) break;
        size_t op_ip = fr->ip;
        uint8_t op = f->code[fr->ip++];
        const char *cur_file = NULL;
        int cur_line = bc_line_for_ip(c, f, op_ip, &cur_file);
        Diagnostic rerr; diag_clear(&rerr);

        switch (op) {
            case OP_CONST: {
                if (fr->ip + 2 > f->code_len || sp >= VM_MAX_STACK) goto stack_err;
                uint16_t idx = read_u16(f, &fr->ip);
                if (idx >= c->const_len) goto stack_err;
                stack[sp++] = value_clone(&c->consts[idx]);
                break;
            }
            case OP_NULL: if (sp >= VM_MAX_STACK) goto stack_err; stack[sp++] = value_null(); break;
            case OP_TRUE: if (sp >= VM_MAX_STACK) goto stack_err; stack[sp++] = value_bool(1); break;
            case OP_FALSE: if (sp >= VM_MAX_STACK) goto stack_err; stack[sp++] = value_bool(0); break;
            case OP_POP: if (sp > 0) value_free(&stack[--sp]); break;
            case OP_DUP: if (sp < 1 || sp >= VM_MAX_STACK) goto stack_err; stack[sp] = value_clone(&stack[sp - 1]); sp++; break;
            case OP_GET_LOCAL: {
                uint8_t slot = f->code[fr->ip++];
                if (fr->local_cells[slot]) stack[sp++] = value_clone(&fr->local_cells[slot]->val);
                else stack[sp++] = value_clone(&stack[fr->base + slot]);
                break;
            }
            case OP_SET_LOCAL: {
                uint8_t slot = f->code[fr->ip++];
                if (sp < 1) goto stack_err;
                if (fr->local_cells[slot]) { value_free(&fr->local_cells[slot]->val); fr->local_cells[slot]->val = value_clone(&stack[sp - 1]); }
                else { value_free(&stack[fr->base + slot]); stack[fr->base + slot] = value_clone(&stack[sp - 1]); }
                break;
            }
            case OP_GET_UPVAL: {
                uint8_t u = f->code[fr->ip++];
                if (!fr->closure || u >= fr->closure->cap_count) goto stack_err;
                stack[sp++] = value_clone(&fr->closure->caps[u].cell->val);
                break;
            }
            case OP_SET_UPVAL: {
                uint8_t u = f->code[fr->ip++];
                if (!fr->closure || u >= fr->closure->cap_count || sp < 1) goto stack_err;
                value_free(&fr->closure->caps[u].cell->val);
                fr->closure->caps[u].cell->val = value_clone(&stack[sp - 1]);
                break;
            }
            case OP_CLOSE_UPVAL: {
                if (sp > 0) {
                    int slot = sp - 1 - fr->base;
                    if (slot >= 0 && slot < 256 && fr->local_cells[slot]) {
                        zcell_release(fr->local_cells[slot]);
                        fr->local_cells[slot] = NULL;
                    }
                    value_free(&stack[--sp]);
                }
                break;
            }
            case OP_DEF_GLOBAL: {
                uint16_t ni = read_u16(f, &fr->ip);
                if (sp < 1 || ni >= c->const_len) goto stack_err;
                map_set(globals, c->consts[ni].as.str->data, stack[--sp]);
                break;
            }
            case OP_GET_GLOBAL: {
                uint16_t ni = read_u16(f, &fr->ip);
                if (ni >= c->const_len) goto stack_err;
                const char *nm = c->consts[ni].as.str->data;
                ZValue v = value_null();
                if (!map_get(globals, nm, &v)) {
                    diag_set(err, DIAG_RUNTIME, cur_file, cur_line, 0, "undefined variable '%s'", nm);
                    rc = -1; goto cleanup;
                }
                stack[sp++] = v;
                break;
            }
            case OP_SET_GLOBAL: {
                uint16_t ni = read_u16(f, &fr->ip);
                if (sp < 1 || ni >= c->const_len) goto stack_err;
                map_set(globals, c->consts[ni].as.str->data, value_clone(&stack[sp - 1]));
                break;
            }
            case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV: case OP_MOD:
            case OP_EQ: case OP_NE: case OP_LT: case OP_LE: case OP_GT: case OP_GE: {
                if (sp < 2) goto stack_err;
                ZValue r = stack[--sp], l = stack[--sp], out = value_null();
                int brc = vm_binop(op, &l, &r, &out, &rerr, cur_file, cur_line);
                value_free(&l); value_free(&r);
                if (brc != 0) {
                    if (vm_unwind(frames, &fc, tries, &tc, stack, &sp, vm_err_map(diag_kind_name(rerr.kind), rerr.message, cur_line), err, c, cur_file, cur_line) != 0) { rc = -1; goto cleanup; }
                } else stack[sp++] = out;
                break;
            }
            case OP_NEG:
                if (sp < 1) goto stack_err;
                if (stack[sp - 1].kind == TYPE_INT) stack[sp - 1].as.int_val = -stack[sp - 1].as.int_val;
                else if (stack[sp - 1].kind == TYPE_FLOAT) stack[sp - 1].as.float_val = -stack[sp - 1].as.float_val;
                else goto stack_err;
                break;
            case OP_NOT:
                if (sp < 1 || stack[sp - 1].kind != TYPE_BOOL) goto stack_err;
                stack[sp - 1].as.bool_val = !stack[sp - 1].as.bool_val;
                break;
            case OP_JUMP: { uint16_t off = read_u16(f, &fr->ip); fr->ip += off; break; }
            case OP_JUMP_IF_FALSE: {
                uint16_t off = read_u16(f, &fr->ip);
                if (sp < 1) goto stack_err;
                if (stack[sp - 1].kind == TYPE_BOOL && !stack[sp - 1].as.bool_val) fr->ip += off;
                break;
            }
            case OP_LOOP: { uint16_t off = read_u16(f, &fr->ip); fr->ip -= off; break; }
            case OP_CLOSURE: {
                uint16_t fi = read_u16(f, &fr->ip);
                if (fi >= c->func_len) goto stack_err;
                const BcFunc *nf = &c->funcs[fi];
                ZClosure *cl = zclosure_new_ast(NULL);
                cl->is_bc = 1; cl->bc_func_idx = fi;
                for (size_t u = 0; u < nf->upval_count; u++) {
                    uint8_t is_loc = nf->upvals[u].is_local, idx = nf->upvals[u].index;
                    ZCell *cell = NULL;
                    if (is_loc) {
                        if (!fr->local_cells[idx]) fr->local_cells[idx] = zcell_new(value_clone(&stack[fr->base + idx]));
                        cell = fr->local_cells[idx];
                    } else if (fr->closure && idx < fr->closure->cap_count) {
                        cell = fr->closure->caps[idx].cell;
                    }
                    char ukey[16]; snprintf(ukey, sizeof(ukey), "u%zu", u);
                    if (cell) zclosure_add_cap(cl, ukey, TYPE_ANY, 0, cell);
                }
                stack[sp++] = value_func(cl);
                break;
            }
            case OP_CALL: {
                uint8_t argc = f->code[fr->ip++];
                if (sp < argc + 1 || fc >= VM_MAX_FRAMES) goto stack_err;
                ZValue callee = stack[sp - argc - 1];
                if (callee.kind != TYPE_FUNC || !callee.as.func || !callee.as.func->is_bc) goto stack_err;
                ZClosure *cl = zclosure_retain(callee.as.func);
                const BcFunc *nf = &c->funcs[cl->bc_func_idx];
                if (argc != nf->arity) { zclosure_release(cl); diag_set(err, DIAG_TYPE, cur_file, cur_line, 0, "arity mismatch"); rc = -1; goto cleanup; }
                int new_base = sp - argc;
                value_free(&stack[new_base - 1]);
                for (int k = 0; k < argc; k++) stack[new_base - 1 + k] = stack[new_base + k];
                sp--;
                VmFrame *nfr = &frames[fc++];
                memset(nfr, 0, sizeof(*nfr));
                nfr->func = nf; nfr->closure = cl; nfr->ip = 0; nfr->base = new_base - 1;
                break;
            }
            case OP_CALL_NAME: {
                uint16_t ni = read_u16(f, &fr->ip);
                uint8_t argc = f->code[fr->ip++];
                if (ni >= c->const_len || sp < argc) goto stack_err;
                const char *nm = c->consts[ni].as.str->data;
                ZValue gv = value_null();
                if (map_get(globals, nm, &gv) && gv.kind == TYPE_FUNC && gv.as.func && gv.as.func->is_bc) {
                    ZClosure *cl = zclosure_retain(gv.as.func);
                    value_free(&gv);
                    const BcFunc *nf = &c->funcs[cl->bc_func_idx];
                    if (argc != nf->arity) {
                        zclosure_release(cl);
                        diag_set(err, DIAG_TYPE, cur_file, cur_line, 0,
                                 "function '%s' expects %u args, got %u", nm, (unsigned)nf->arity, (unsigned)argc);
                        rc = -1; goto cleanup;
                    }
                    if (fc >= VM_MAX_FRAMES) { zclosure_release(cl); goto stack_err; }
                    VmFrame *nfr = &frames[fc++];
                    memset(nfr, 0, sizeof(*nfr));
                    nfr->func = nf; nfr->closure = cl; nfr->ip = 0; nfr->base = sp - argc;
                } else {
                    value_free(&gv);
                    ZValue out = value_null();
                    bctx.current_file = cur_file;
                    if (builtin_dispatch(&bctx, nm, &stack[sp - argc], argc, &out, &rerr, cur_line, 0) != 0) {
                        for (int k = 0; k < argc; k++) value_free(&stack[--sp]);
                        if (vm_unwind(frames, &fc, tries, &tc, stack, &sp, vm_err_map(diag_kind_name(rerr.kind), rerr.message, cur_line), err, c, cur_file, cur_line) != 0) { rc = -1; goto cleanup; }
                    } else {
                        for (int k = 0; k < argc; k++) value_free(&stack[--sp]);
                        stack[sp++] = out;
                    }
                }
                break;
            }
            case OP_RETURN: {
                if (sp < 1) goto stack_err;
                ZValue ret = stack[--sp];
                VmFrame *done = &frames[--fc];
                while (tc > 0 && tries[tc - 1].frame_idx >= fc) tc--;
                frame_release_cells(done, 0);
                zclosure_release(done->closure);
                while (sp > done->base) value_free(&stack[--sp]);
                stack[sp++] = ret;
                break;
            }
            case OP_ARRAY: {
                uint16_t cnt = read_u16(f, &fr->ip);
                if (sp < cnt) goto stack_err;
                ZArray *arr = array_new();
                for (uint16_t k = 0; k < cnt; k++) array_push(arr, stack[sp - cnt + k]);
                sp -= cnt; stack[sp++] = value_array(arr);
                break;
            }
            case OP_MAP: {
                uint16_t cnt = read_u16(f, &fr->ip);
                if (sp < (int)cnt * 2) goto stack_err;
                ZMap *m = map_new();
                for (uint16_t k = 0; k < cnt; k++) {
                    ZValue kv = stack[sp - cnt * 2 + k * 2];
                    ZValue vv = stack[sp - cnt * 2 + k * 2 + 1];
                    if (kv.kind == TYPE_STRING && kv.as.str) map_set(m, kv.as.str->data, vv);
                    else value_free(&vv);
                    value_free(&kv);
                }
                sp -= cnt * 2; stack[sp++] = value_map(m);
                break;
            }
            case OP_INDEX_GET: {
                if (sp < 2) goto stack_err;
                ZValue idx = stack[--sp], obj = stack[--sp], out = value_null();
                int grc = -1;
                if (obj.kind == TYPE_ARRAY && idx.kind == TYPE_INT) grc = array_get(obj.as.arr, idx.as.int_val, &out, &rerr, cur_file, cur_line, 0);
                else if (obj.kind == TYPE_MAP && idx.kind == TYPE_STRING && idx.as.str) grc = map_get_checked(obj.as.map, idx.as.str->data, &out, &rerr, cur_file, cur_line, 0);
                else if (obj.kind == TYPE_STRING && idx.kind == TYPE_INT && idx.as.int_val >= 0 && (size_t)idx.as.int_val < obj.as.str->len) { out = value_char(obj.as.str->data[idx.as.int_val]); grc = 0; }
                else diag_set(&rerr, DIAG_RUNTIME, cur_file, cur_line, 0, "invalid index");
                value_free(&obj); value_free(&idx);
                if (grc != 0) { if (vm_unwind(frames, &fc, tries, &tc, stack, &sp, vm_err_map(diag_kind_name(rerr.kind), rerr.message, cur_line), err, c, cur_file, cur_line) != 0) { rc = -1; goto cleanup; } }
                else stack[sp++] = out;
                break;
            }
            case OP_INDEX_SET: {
                if (sp < 3) goto stack_err;
                ZValue val = stack[--sp], idx = stack[--sp], obj = stack[--sp];
                if (obj.kind == TYPE_ARRAY && idx.kind == TYPE_INT) array_set(obj.as.arr, idx.as.int_val, val, &rerr, cur_file, cur_line, 0);
                else if (obj.kind == TYPE_MAP && idx.kind == TYPE_STRING && idx.as.str) map_set(obj.as.map, idx.as.str->data, val);
                else value_free(&val);
                value_free(&idx); stack[sp++] = obj;
                break;
            }
            case OP_TRY_PUSH: {
                uint16_t off = read_u16(f, &fr->ip);
                if (tc < VM_MAX_TRY) { tries[tc].frame_idx = fc - 1; tries[tc].catch_ip = fr->ip + off; tries[tc].sp = sp; tc++; }
                break;
            }
            case OP_TRY_POP: if (tc > 0) tc--; break;
            case OP_THROW: {
                if (sp < 1) goto stack_err;
                ZValue exc = stack[--sp];
                if (vm_unwind(frames, &fc, tries, &tc, stack, &sp, exc, err, c, cur_file, cur_line) != 0) { rc = -1; goto cleanup; }
                break;
            }
            case OP_PRINT: case OP_PRINTLN: {
                uint8_t argc = f->code[fr->ip++];
                if (sp < argc) goto stack_err;
                for (int i = 0; i < argc; i++) {
                    if (i > 0) fputc(' ', stdout);
                    char *s = value_to_cstr(&stack[sp - argc + i]);
                    if (s) { fputs(s, stdout); free(s); }
                }
                for (int i = 0; i < argc; i++) value_free(&stack[--sp]);
                if (op == OP_PRINTLN) fputc('\n', stdout);
                fflush(stdout);
                stack[sp++] = value_void();
                break;
            }
            case OP_HALT: rc = 0; goto cleanup;
            default: goto stack_err;
        }
    }
    goto cleanup;
stack_err:
    diag_set(err, DIAG_RUNTIME, "<vm>", 0, 0, "bytecode VM stack/opcode error");
    rc = -1;
cleanup:
    for (int i = 0; i < fc; i++) { frame_release_cells(&frames[i], 0); zclosure_release(frames[i].closure); }
    for (int i = 0; i < sp; i++) value_free(&stack[i]);
    free(stack); free(frames);
    if (globals) map_free(globals);
    eval_ctx_free(&bctx);
    return rc;
}
