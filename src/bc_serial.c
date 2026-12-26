#include "bytecode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t crc32_update(uint32_t crc, const uint8_t *buf, size_t len) {
    for (size_t i = 0; i < len; i++) {
        crc ^= buf[i];
        for (int b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320U & (uint32_t)(-(int32_t)(crc & 1U)));
    }
    return crc;
}

static void put_u16(uint8_t **b, size_t *l, size_t *cap, uint16_t v) {
    if (*l + 2 > *cap) { *cap = *cap ? *cap * 2 : 256; while (*cap < *l + 2) *cap *= 2; *b = realloc(*b, *cap); }
    (*b)[(*l)++] = (uint8_t)(v & 0xFF); (*b)[(*l)++] = (uint8_t)((v >> 8) & 0xFF);
}

static void put_u32(uint8_t **b, size_t *l, size_t *cap, uint32_t v) {
    put_u16(b, l, cap, (uint16_t)(v & 0xFFFF)); put_u16(b, l, cap, (uint16_t)(v >> 16));
}

static void put_u64(uint8_t **b, size_t *l, size_t *cap, uint64_t v) {
    put_u32(b, l, cap, (uint32_t)(v & 0xFFFFFFFFU)); put_u32(b, l, cap, (uint32_t)(v >> 32));
}

static void put_bytes(uint8_t **b, size_t *l, size_t *cap, const void *src, size_t n) {
    if (n == 0) return;
    if (*l + n > *cap) { *cap = *cap ? *cap * 2 : 256; while (*cap < *l + n) *cap *= 2; *b = realloc(*b, *cap); }
    memcpy(*b + *l, src, n); *l += n;
}

static int get_u8(const uint8_t *b, size_t len, size_t *pos, uint8_t *out) {
    if (*pos + 1 > len) return -1;
    *out = b[(*pos)++];
    return 0;
}
static int get_u16(const uint8_t *b, size_t len, size_t *pos, uint16_t *out) {
    if (*pos + 2 > len) return -1;
    *out = (uint16_t)b[*pos] | ((uint16_t)b[*pos + 1] << 8); *pos += 2; return 0;
}
static int get_u32(const uint8_t *b, size_t len, size_t *pos, uint32_t *out) {
    uint16_t lo, hi;
    if (get_u16(b, len, pos, &lo) != 0 || get_u16(b, len, pos, &hi) != 0) return -1;
    *out = (uint32_t)lo | ((uint32_t)hi << 16); return 0;
}
static int get_u64(const uint8_t *b, size_t len, size_t *pos, uint64_t *out) {
    uint32_t lo, hi;
    if (get_u32(b, len, pos, &lo) != 0 || get_u32(b, len, pos, &hi) != 0) return -1;
    *out = (uint64_t)lo | ((uint64_t)hi << 32); return 0;
}

static char *dup_cstr(const char *s, size_t n) {
    char *p = malloc(n + 1);
    if (!p) return NULL;
    if (n > 0) memcpy(p, s, n);
    p[n] = '\0'; return p;
}

int bc_is_zbc_file(const char *path) {
    if (!path) return 0;
    size_t n = strlen(path);
    return n >= 4 && strcmp(path + n - 4, ".zbc") == 0;
}

int bc_add_file(BcChunk *c, const char *path) {
    const char *p = path ? path : "<input>";
    for (size_t i = 0; i < c->file_len; i++) {
        if (strcmp(c->files[i], p) == 0) return (int)i;
    }
    if (c->file_len >= c->file_cap) {
        size_t nc = c->file_cap ? c->file_cap * 2 : 4;
        char **tmp = realloc(c->files, nc * sizeof(*tmp));
        if (!tmp) return -1;
        c->files = tmp; c->file_cap = nc;
    }
    c->files[c->file_len] = dup_cstr(p, strlen(p));
    return (int)c->file_len++;
}

int bc_add_const(BcChunk *c, ZValue v) {
    for (size_t i = 0; i < c->const_len; i++) {
        if (value_equals(&c->consts[i], &v)) { value_free(&v); return (int)i; }
    }
    if (c->const_len >= c->const_cap) {
        size_t nc = c->const_cap ? c->const_cap * 2 : 16;
        ZValue *tmp = realloc(c->consts, nc * sizeof(*tmp));
        if (!tmp) { value_free(&v); return -1; }
        c->consts = tmp; c->const_cap = nc;
    }
    c->consts[c->const_len] = v;
    return (int)c->const_len++;
}

int bc_emit_u8(BcFunc *f, uint8_t b, int line, uint16_t file_idx) {
    if (f->code_len >= f->code_cap) {
        size_t nc = f->code_cap ? f->code_cap * 2 : 64;
        uint8_t *tmp = realloc(f->code, nc);
        if (!tmp) return -1;
        f->code = tmp; f->code_cap = nc;
    }
    f->code[f->code_len++] = b;
    uint16_t ln = (line > 0 && line < 65535) ? (uint16_t)line : 0;
    if (f->line_len > 0 && f->lines[f->line_len - 1].line == ln &&
        f->lines[f->line_len - 1].file_idx == file_idx) {
        f->lines[f->line_len - 1].ip_end = (uint32_t)f->code_len;
    } else {
        if (f->line_len >= f->line_cap) {
            size_t nc = f->line_cap ? f->line_cap * 2 : 16;
            BcLineRun *tmp = realloc(f->lines, nc * sizeof(*tmp));
            if (!tmp) return -1;
            f->lines = tmp; f->line_cap = nc;
        }
        f->lines[f->line_len].ip_end = (uint32_t)f->code_len;
        f->lines[f->line_len].line = ln;
        f->lines[f->line_len].file_idx = file_idx;
        f->line_len++;
    }
    return 0;
}

int bc_emit_u16(BcFunc *f, uint16_t v, int line, uint16_t file_idx) {
    return (bc_emit_u8(f, (uint8_t)(v & 0xFF), line, file_idx) ||
            bc_emit_u8(f, (uint8_t)((v >> 8) & 0xFF), line, file_idx)) ? -1 : 0;
}

void bc_patch_u16(BcFunc *f, size_t pos, uint16_t v) {
    if (pos + 2 <= f->code_len) {
        f->code[pos] = (uint8_t)(v & 0xFF);
        f->code[pos + 1] = (uint8_t)((v >> 8) & 0xFF);
    }
}

int bc_line_for_ip(const BcChunk *c, const BcFunc *f, size_t ip, const char **out_file) {
    if (!f || f->line_len == 0) { if (out_file) *out_file = "<zbc>"; return 0; }
    for (size_t i = 0; i < f->line_len; i++) {
        if (ip < (size_t)f->lines[i].ip_end) {
            if (out_file) *out_file = (c && f->lines[i].file_idx < c->file_len) ? c->files[f->lines[i].file_idx] : "<zbc>";
            return (int)f->lines[i].line;
        }
    }
    const BcLineRun *last = &f->lines[f->line_len - 1];
    if (out_file) *out_file = (c && last->file_idx < c->file_len) ? c->files[last->file_idx] : "<zbc>";
    return (int)last->line;
}

void bc_chunk_free(BcChunk *c) {
    if (!c) return;
    for (size_t i = 0; i < c->const_len; i++) value_free(&c->consts[i]);
    free(c->consts);
    for (size_t i = 0; i < c->func_len; i++) {
        free(c->funcs[i].name); free(c->funcs[i].upvals);
        free(c->funcs[i].code); free(c->funcs[i].lines);
    }
    free(c->funcs);
    for (size_t i = 0; i < c->file_len; i++) free(c->files[i]);
    free(c->files);
    memset(c, 0, sizeof(*c));
}

int bc_write_file(const BcChunk *c, const char *path, Diagnostic *err) {
    if (!c || !path || c->func_len == 0) {
        diag_set(err, DIAG_IO, path, 0, 0, "invalid bytecode chunk"); return -1;
    }
    uint8_t *buf = NULL; size_t len = 0, cap = 0;
    put_bytes(&buf, &len, &cap, ZEVQIR_ZBC_MAGIC, 4);
    put_u16(&buf, &len, &cap, ZEVQIR_ZBC_VERSION);
    put_u16(&buf, &len, &cap, 0);
    put_u32(&buf, &len, &cap, (uint32_t)c->const_len);
    put_u32(&buf, &len, &cap, (uint32_t)c->funcs[0].code_len);
    put_u32(&buf, &len, &cap, (uint32_t)c->file_len);
    put_u32(&buf, &len, &cap, (uint32_t)c->funcs[0].line_len);
    put_u32(&buf, &len, &cap, 0); /* CRC32 placeholder at offset 24 */

    for (size_t i = 0; i < c->file_len; i++) {
        uint32_t fl = (uint32_t)strlen(c->files[i]);
        put_u32(&buf, &len, &cap, fl);
        put_bytes(&buf, &len, &cap, c->files[i], fl);
    }
    for (size_t i = 0; i < c->const_len; i++) {
        const ZValue *v = &c->consts[i];
        uint8_t kb = (uint8_t)v->kind;
        put_bytes(&buf, &len, &cap, &kb, 1);
        if (v->kind == TYPE_INT) put_u64(&buf, &len, &cap, (uint64_t)v->as.int_val);
        else if (v->kind == TYPE_FLOAT) { uint64_t bits; memcpy(&bits, &v->as.float_val, 8); put_u64(&buf, &len, &cap, bits); }
        else if (v->kind == TYPE_BOOL) { uint8_t b = v->as.bool_val ? 1 : 0; put_bytes(&buf, &len, &cap, &b, 1); }
        else if (v->kind == TYPE_CHAR) { put_bytes(&buf, &len, &cap, &v->as.char_val, 1); }
        else if (v->kind == TYPE_STRING && v->as.str) {
            put_u32(&buf, &len, &cap, (uint32_t)v->as.str->len);
            put_bytes(&buf, &len, &cap, v->as.str->data, v->as.str->len);
        }
    }
    put_u32(&buf, &len, &cap, (uint32_t)c->func_len);
    for (size_t i = 0; i < c->func_len; i++) {
        const BcFunc *f = &c->funcs[i];
        const char *nm = f->name ? f->name : "<fn>";
        uint32_t nl = (uint32_t)strlen(nm);
        put_u32(&buf, &len, &cap, nl); put_bytes(&buf, &len, &cap, nm, nl);
        put_bytes(&buf, &len, &cap, &f->arity, 1);
        put_bytes(&buf, &len, &cap, &f->upval_count, 1);
        for (size_t u = 0; u < f->upval_count; u++) {
            put_bytes(&buf, &len, &cap, &f->upvals[u].is_local, 1);
            put_bytes(&buf, &len, &cap, &f->upvals[u].index, 1);
        }
        put_u32(&buf, &len, &cap, (uint32_t)f->code_len);
        put_bytes(&buf, &len, &cap, f->code, f->code_len);
        put_u32(&buf, &len, &cap, (uint32_t)f->line_len);
        for (size_t l = 0; l < f->line_len; l++) {
            put_u32(&buf, &len, &cap, f->lines[l].ip_end);
            put_u16(&buf, &len, &cap, f->lines[l].line);
            put_u16(&buf, &len, &cap, f->lines[l].file_idx);
        }
    }
    uint32_t crc = crc32_update(0xFFFFFFFFU, buf + ZEVQIR_ZBC_HEADER_SIZE, len - ZEVQIR_ZBC_HEADER_SIZE) ^ 0xFFFFFFFFU;
    buf[24] = (uint8_t)(crc & 0xFF); buf[25] = (uint8_t)((crc >> 8) & 0xFF);
    buf[26] = (uint8_t)((crc >> 16) & 0xFF); buf[27] = (uint8_t)((crc >> 24) & 0xFF);

    FILE *fp = fopen(path, "wb");
    if (!fp) { free(buf); diag_set(err, DIAG_IO, path, 0, 0, "cannot write .zbc file"); return -1; }
    size_t wr = fwrite(buf, 1, len, fp);
    fclose(fp); free(buf);
    if (wr != len) { diag_set(err, DIAG_IO, path, 0, 0, "short write to .zbc file"); return -1; }
    return 0;
}

int bc_read_file(const char *path, BcChunk *out, Diagnostic *err) {
    memset(out, 0, sizeof(*out));
    FILE *fp = fopen(path, "rb");
    if (!fp) { diag_set(err, DIAG_IO, path, 0, 0, "cannot open .zbc file"); return -1; }
    fseek(fp, 0, SEEK_END); long fsz = ftell(fp); fseek(fp, 0, SEEK_SET);
    if (fsz < (long)ZEVQIR_ZBC_HEADER_SIZE || (uint64_t)fsz > ZEVQIR_ZBC_MAX_CODE) {
        fclose(fp); diag_set(err, DIAG_IO, path, 0, 0, "invalid .zbc file size"); return -1;
    }
    uint8_t *buf = malloc((size_t)fsz);
    if (!buf || fread(buf, 1, (size_t)fsz, fp) != (size_t)fsz) {
        fclose(fp); free(buf); diag_set(err, DIAG_IO, path, 0, 0, "failed reading .zbc file"); return -1;
    }
    fclose(fp);
    if (memcmp(buf, ZEVQIR_ZBC_MAGIC, 4) != 0) {
        free(buf); diag_set(err, DIAG_IO, path, 0, 0, "invalid .zbc magic header"); return -1;
    }
    size_t pos = 4; uint16_t ver = 0, flags = 0; uint32_t cc = 0, clen = 0, fc = 0, lrc = 0, stored_crc = 0;
    if (get_u16(buf, (size_t)fsz, &pos, &ver) != 0 || ver != ZEVQIR_ZBC_VERSION ||
        get_u16(buf, (size_t)fsz, &pos, &flags) != 0 || get_u32(buf, (size_t)fsz, &pos, &cc) != 0 ||
        get_u32(buf, (size_t)fsz, &pos, &clen) != 0 || get_u32(buf, (size_t)fsz, &pos, &fc) != 0 ||
        get_u32(buf, (size_t)fsz, &pos, &lrc) != 0 || get_u32(buf, (size_t)fsz, &pos, &stored_crc) != 0) {
        free(buf); diag_set(err, DIAG_IO, path, 0, 0, "unsupported or corrupt .zbc header"); return -1;
    }
    (void)flags; (void)clen; (void)lrc;
    uint32_t calc = crc32_update(0xFFFFFFFFU, buf + ZEVQIR_ZBC_HEADER_SIZE, (size_t)fsz - ZEVQIR_ZBC_HEADER_SIZE) ^ 0xFFFFFFFFU;
    if (calc != stored_crc) { free(buf); diag_set(err, DIAG_IO, path, 0, 0, ".zbc CRC32 checksum mismatch"); return -1; }

    for (uint32_t i = 0; i < fc; i++) {
        uint32_t fl = 0;
        if (get_u32(buf, (size_t)fsz, &pos, &fl) != 0 || pos + fl > (size_t)fsz) goto bad;
        char *s = dup_cstr((const char *)(buf + pos), fl); pos += fl;
        bc_add_file(out, s); free(s);
    }
    for (uint32_t i = 0; i < cc; i++) {
        uint8_t k = 0;
        if (get_u8(buf, (size_t)fsz, &pos, &k) != 0) goto bad;
        ZValue v = value_null();
        if (k == TYPE_INT) { uint64_t u; if (get_u64(buf, (size_t)fsz, &pos, &u) != 0) goto bad; v = value_int((int64_t)u); }
        else if (k == TYPE_FLOAT) { uint64_t u; double d; if (get_u64(buf, (size_t)fsz, &pos, &u) != 0) goto bad; memcpy(&d, &u, 8); v = value_float(d); }
        else if (k == TYPE_BOOL) { uint8_t b; if (get_u8(buf, (size_t)fsz, &pos, &b) != 0) goto bad; v = value_bool(b); }
        else if (k == TYPE_CHAR) { uint8_t ch; if (get_u8(buf, (size_t)fsz, &pos, &ch) != 0) goto bad; v = value_char((char)ch); }
        else if (k == TYPE_STRING) { uint32_t sl; if (get_u32(buf, (size_t)fsz, &pos, &sl) != 0 || pos + sl > (size_t)fsz) goto bad; v = value_string((const char *)(buf + pos), sl); pos += sl; }
        bc_add_const(out, v);
    }
    uint32_t fcount = 0;
    if (get_u32(buf, (size_t)fsz, &pos, &fcount) != 0 || fcount == 0 || fcount > 65536U) goto bad;
    out->funcs = calloc(fcount, sizeof(BcFunc)); out->func_len = fcount; out->func_cap = fcount;
    for (uint32_t i = 0; i < fcount; i++) {
        BcFunc *f = &out->funcs[i]; uint32_t nl = 0, code_n = 0, ln_n = 0;
        if (get_u32(buf, (size_t)fsz, &pos, &nl) != 0 || pos + nl > (size_t)fsz) goto bad;
        f->name = dup_cstr((const char *)(buf + pos), nl); pos += nl;
        if (get_u8(buf, (size_t)fsz, &pos, &f->arity) != 0 || get_u8(buf, (size_t)fsz, &pos, &f->upval_count) != 0) goto bad;
        if (f->upval_count > 0) {
            f->upvals = calloc(f->upval_count, sizeof(BcUpvalDesc));
            for (size_t u = 0; u < f->upval_count; u++) {
                if (get_u8(buf, (size_t)fsz, &pos, &f->upvals[u].is_local) != 0 ||
                    get_u8(buf, (size_t)fsz, &pos, &f->upvals[u].index) != 0) goto bad;
            }
        }
        if (get_u32(buf, (size_t)fsz, &pos, &code_n) != 0 || code_n > ZEVQIR_ZBC_MAX_CODE || pos + code_n > (size_t)fsz) goto bad;
        f->code = malloc(code_n ? code_n : 1); if (code_n) memcpy(f->code, buf + pos, code_n);
        f->code_len = code_n; f->code_cap = code_n ? code_n : 1; pos += code_n;
        if (get_u32(buf, (size_t)fsz, &pos, &ln_n) != 0 || ln_n > 1000000U) goto bad;
        f->lines = ln_n ? calloc(ln_n, sizeof(BcLineRun)) : NULL; f->line_len = ln_n; f->line_cap = ln_n;
        for (uint32_t l = 0; l < ln_n; l++) {
            if (get_u32(buf, (size_t)fsz, &pos, &f->lines[l].ip_end) != 0 ||
                get_u16(buf, (size_t)fsz, &pos, &f->lines[l].line) != 0 ||
                get_u16(buf, (size_t)fsz, &pos, &f->lines[l].file_idx) != 0) goto bad;
            if (out->file_len > 0 && f->lines[l].file_idx >= out->file_len) goto bad;
        }
    }
    out->code = out->funcs[0].code; out->code_len = out->funcs[0].code_len;
    free(buf); return 0;
bad:
    free(buf); bc_chunk_free(out);
    diag_set(err, DIAG_IO, path, 0, 0, "corrupt .zbc payload");
    return -1;
}
