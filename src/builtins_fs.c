#include "builtins.h"
#include "array.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define TokenType WinTokenType
#include <windows.h>
#undef TokenType
#include <direct.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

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

static int cmp_zstr(const void *a, const void *b) {
    const ZValue *va = (const ZValue *)a, *vb = (const ZValue *)b;
    return strcmp(va->as.str->data, vb->as.str->data);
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
    if (strcmp(name, "fs_write") == 0) { *handled = 1; return write_mode(ctx, "wb", args, argc, out, err, line, col); }
    if (strcmp(name, "fs_append") == 0) { *handled = 1; return write_mode(ctx, "ab", args, argc, out, err, line, col); }
    if (strcmp(name, "fs_exists") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "fs_exists expects (string)");
            return -1;
        }
        const char *p = args[0].as.str->data;
#ifdef _WIN32
        DWORD attr = GetFileAttributesA(p);
        *out = value_bool(attr != INVALID_FILE_ATTRIBUTES);
#else
        struct stat st;
        *out = value_bool(stat(p, &st) == 0);
#endif
        return 0;
    }
    if (strcmp(name, "fs_mkdir") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "fs_mkdir expects (string)");
            return -1;
        }
        const char *p = args[0].as.str->data;
#ifdef _WIN32
        int rc = _mkdir(p);
#else
        int rc = mkdir(p, 0755);
#endif
        if (rc != 0 && errno != EEXIST) {
            diag_set(err, DIAG_IO, p, line, col, "fs_mkdir failed: %s", strerror(errno));
            return -1;
        }
        *out = value_bool(1);
        return 0;
    }
    if (strcmp(name, "fs_remove") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "fs_remove expects (string)");
            return -1;
        }
        const char *p = args[0].as.str->data;
        if (remove(p) != 0) {
            diag_set(err, DIAG_IO, p, line, col, "fs_remove failed: %s", strerror(errno));
            return -1;
        }
        *out = value_bool(1);
        return 0;
    }
    if (strcmp(name, "fs_list") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "fs_list expects (string)");
            return -1;
        }
        const char *dir = args[0].as.str->data;
        ZArray *arr = array_new();
#ifdef _WIN32
        char pat[1024];
        snprintf(pat, sizeof(pat), "%s\\*", dir);
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA(pat, &fd);
        if (h == INVALID_HANDLE_VALUE) {
            array_free(arr);
            diag_set(err, DIAG_IO, dir, line, col, "fs_list failed");
            return -1;
        }
        do {
            if (strcmp(fd.cFileName, ".") != 0 && strcmp(fd.cFileName, "..") != 0) {
                array_push(arr, value_string_cstr(fd.cFileName));
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
#else
        DIR *dp = opendir(dir);
        if (!dp) {
            array_free(arr);
            diag_set(err, DIAG_IO, dir, line, col, "fs_list failed: %s", strerror(errno));
            return -1;
        }
        struct dirent *de;
        while ((de = readdir(dp)) != NULL) {
            if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0) {
                array_push(arr, value_string_cstr(de->d_name));
            }
        }
        closedir(dp);
#endif
        if (arr->len > 1) qsort(arr->items, arr->len, sizeof(ZValue), cmp_zstr);
        *out = value_array(arr);
        return 0;
    }
    return 0;
}
