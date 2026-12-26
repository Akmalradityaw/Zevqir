#include "builtins.h"
#include "array.h"
#include "cast.h"
#include "dotenv.h"
#include "json.h"
#include "map.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int as_num(const ZValue *v, double *out) {
    if (v->kind == TYPE_INT) { *out = (double)v->as.int_val; return 0; }
    if (v->kind == TYPE_FLOAT) { *out = v->as.float_val; return 0; }
    return -1;
}

static int handle_str(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                      int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "str_len") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "str_len expects (string)"); return -1; }
        *out = value_int((int64_t)args[0].as.str->len); return 0;
    }
    if (strcmp(name, "str_upper") == 0 || strcmp(name, "str_lower") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "%s expects (string)", name); return -1; }
        int up = (name[4] == 'u');
        size_t n = args[0].as.str->len;
        char *buf = malloc(n + 1);
        if (!buf) return -1;
        for (size_t i = 0; i < n; i++) {
            unsigned char c = (unsigned char)args[0].as.str->data[i];
            buf[i] = (char)(up ? toupper(c) : tolower(c));
        }
        buf[n] = '\0';
        *out = value_string(buf, n);
        free(buf);
        return 0;
    }
    if (strcmp(name, "str_trim") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "str_trim expects (string)"); return -1; }
        const char *s = args[0].as.str->data;
        size_t a = 0, b = args[0].as.str->len;
        while (a < b && isspace((unsigned char)s[a])) a++;
        while (b > a && isspace((unsigned char)s[b - 1])) b--;
        *out = value_string(s + a, b - a);
        return 0;
    }
    if (strcmp(name, "str_contains") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "str_contains expects (string, string)"); return -1;
        }
        *out = value_bool(strstr(args[0].as.str->data, args[1].as.str->data) != NULL);
        return 0;
    }
    if (strcmp(name, "str_split") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_STRING || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "str_split expects (string, string)"); return -1;
        }
        const char *s = args[0].as.str->data;
        const char *d = args[1].as.str->data;
        size_t dlen = args[1].as.str->len;
        if (dlen == 0) { diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "str_split delimiter cannot be empty"); return -1; }
        ZArray *arr = array_new();
        const char *cur = s;
        for (;;) {
            const char *hit = strstr(cur, d);
            if (!hit) { array_push(arr, value_string_cstr(cur)); break; }
            array_push(arr, value_string(cur, (size_t)(hit - cur)));
            cur = hit + dlen;
        }
        *out = value_array(arr);
        return 0;
    }
    return 0;
}

int builtin_std_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                     int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "len") == 0) {
        *handled = 1;
        if (argc != 1) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "len expects 1 arg"); return -1; }
        if (args[0].kind == TYPE_ARRAY) { *out = value_int((int64_t)args[0].as.arr->len); return 0; }
        if (args[0].kind == TYPE_MAP) { *out = value_int((int64_t)args[0].as.map->count); return 0; }
        if (args[0].kind == TYPE_STRING) { *out = value_int((int64_t)args[0].as.str->len); return 0; }
        diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "len not supported for %s", type_name(args[0].kind));
        return -1;
    }
    if (strcmp(name, "push") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_ARRAY) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "push expects (array, value)"); return -1; }
        array_push(args[0].as.arr, value_clone(&args[1]));
        *out = value_int((int64_t)args[0].as.arr->len);
        return 0;
    }
    if (strcmp(name, "pop") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_ARRAY) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "pop expects (array)"); return -1; }
        return array_pop(args[0].as.arr, out, err, ctx->current_file, line, col);
    }
    if (strcmp(name, "has") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_MAP || args[1].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "has expects (map, string)"); return -1; }
        *out = value_bool(map_has(args[0].as.map, args[1].as.str->data));
        return 0;
    }
    if (strcmp(name, "keys") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_MAP) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "keys expects (map)"); return -1; }
        *out = value_array(map_keys(args[0].as.map));
        return 0;
    }
    if (strcmp(name, "remove") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_MAP || args[1].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "remove expects (map, string)"); return -1; }
        *out = value_bool(map_remove(args[0].as.map, args[1].as.str->data));
        return 0;
    }
    int rc = handle_str(ctx, name, args, argc, handled, out, err, line, col);
    if (*handled) return rc;

    double a = 0.0, b = 0.0;
    if (strcmp(name, "math_abs") == 0) {
        *handled = 1;
        if (argc != 1 || as_num(&args[0], &a) != 0) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "math_abs expects number"); return -1; }
        *out = (args[0].kind == TYPE_INT) ? value_int(args[0].as.int_val < 0 ? -args[0].as.int_val : args[0].as.int_val) : value_float(fabs(a));
        return 0;
    }
    if (strcmp(name, "math_sqrt") == 0) {
        *handled = 1;
        if (argc != 1 || as_num(&args[0], &a) != 0) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "math_sqrt expects number"); return -1; }
        if (a < 0.0) { diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "sqrt domain error"); return -1; }
        *out = value_float(sqrt(a)); return 0;
    }
    if (strcmp(name, "math_pow") == 0) {
        *handled = 1;
        if (argc != 2 || as_num(&args[0], &a) != 0 || as_num(&args[1], &b) != 0) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "math_pow expects (num, num)"); return -1; }
        *out = value_float(pow(a, b)); return 0;
    }
    if (strcmp(name, "math_floor") == 0 || strcmp(name, "math_ceil") == 0) {
        *handled = 1;
        if (argc != 1 || as_num(&args[0], &a) != 0) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "%s expects number", name); return -1; }
        *out = value_float(name[5] == 'f' ? floor(a) : ceil(a)); return 0;
    }
    if (strcmp(name, "to_string") == 0 || strcmp(name, "to_int") == 0 || strcmp(name, "to_float") == 0) {
        *handled = 1;
        if (argc != 1) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "%s expects 1 arg", name); return -1; }
        ZTypeKind tk = (name[3] == 's') ? TYPE_STRING : (name[3] == 'i' ? TYPE_INT : TYPE_FLOAT);
        return value_cast(&args[0], tk, out, err, ctx->current_file, line, col);
    }
    if (strcmp(name, "json_parse") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "json_parse expects (string)"); return -1; }
        return json_parse(args[0].as.str->data, args[0].as.str->len, out, err);
    }
    if (strcmp(name, "json_stringify") == 0) {
        *handled = 1;
        if (argc != 1) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "json_stringify expects 1 arg"); return -1; }
        char *s = NULL; size_t n = 0;
        if (json_stringify(&args[0], &s, &n, err) != 0) return -1;
        *out = value_string(s, n);
        free(s);
        return 0;
    }
    if (strcmp(name, "env_load") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "env_load expects (string)"); return -1; }
        if (dotenv_load(args[0].as.str->data, err) != 0) return -1;
        *out = value_bool(1); return 0;
    }
    if (strcmp(name, "env_get") == 0) {
        *handled = 1;
        if (argc < 1 || argc > 2 || args[0].kind != TYPE_STRING) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "env_get expects (string[, string])"); return -1; }
        const char *fb = (argc == 2 && args[1].kind == TYPE_STRING) ? args[1].as.str->data : "";
        *out = value_string_cstr(dotenv_get(args[0].as.str->data, fb));
        return 0;
    }
    return 0;
}
