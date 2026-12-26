#include "builtins.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static int write_mode(EvalContext *ctx, const char *mode, const ZValue *args, size_t argc,
                      ZValue *out, Diagnostic *err, int line, int col) {
    if (argc != 2 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
        diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "fs write/append expects (string, string)");
        return -1;
    }
    const char *path = args[0].as.str->data;
    if (path[0] == '\0') {
        diag_set(err, DIAG_IO, ctx->current_file, line, col, "empty file path");
        return -1;
    }
    FILE *fp = fopen(path, mode);
    if (!fp) {
        diag_set(err, DIAG_IO, path, line, col, "cannot open file for write: %s", strerror(errno));
        return -1;
    }
    size_t len = args[1].as.str->len;
    size_t wr = (len > 0) ? fwrite(args[1].as.str->data, 1, len, fp) : 0;
    int close_rc = fclose(fp);
    if (wr != len || close_rc != 0) {
        diag_set(err, DIAG_IO, path, line, col, "failed writing file");
        return -1;
    }
    *out = value_bool(1);
    return 0;
}

int builtin_fs_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                    int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "fs_read") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "fs_read expects (string)");
            return -1;
        }
        SourceBuffer buf;
        if (file_load_raw(args[0].as.str->data, &buf, err) != 0) return -1;
        *out = value_string(buf.data, buf.length);
        file_free(&buf);
        return 0;
    }
    if (strcmp(name, "fs_write") == 0) {
        *handled = 1;
        return write_mode(ctx, "wb", args, argc, out, err, line, col);
    }
    if (strcmp(name, "fs_append") == 0) {
        *handled = 1;
        return write_mode(ctx, "ab", args, argc, out, err, line, col);
    }
    if (strcmp(name, "fs_exists") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "fs_exists expects (string)");
            return -1;
        }
        FILE *fp = fopen(args[0].as.str->data, "rb");
        if (fp) { fclose(fp); *out = value_bool(1); }
        else { *out = value_bool(0); }
        return 0;
    }
    return 0;
}
