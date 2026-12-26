#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include <unistd.h>
#else
#define WIN32_LEAN_AND_MEAN
#define TokenType WinTokenType
#include <windows.h>
#undef TokenType
#include <time.h>
#endif

#include "builtins.h"

#include <stdio.h>
#include <string.h>

int builtin_time_call(EvalContext *ctx, const char *name, const ZValue *args, size_t argc,
                      int *handled, ZValue *out, Diagnostic *err, int line, int col) {
    if (strcmp(name, "time_now_ms") == 0) {
        *handled = 1;
        if (argc != 0) { diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "time_now_ms expects 0 args"); return -1; }
#ifdef _WIN32
        FILETIME ft;
        GetSystemTimeAsFileTime(&ft);
        unsigned long long t = ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
        /* Convert 100ns since 1601 to ms since 1970 */
        int64_t ms = (int64_t)((t - 116444736000000000ULL) / 10000ULL);
#else
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        int64_t ms = (int64_t)ts.tv_sec * 1000 + (int64_t)(ts.tv_nsec / 1000000L);
#endif
        *out = value_int(ms);
        return 0;
    }
    if (strcmp(name, "time_sleep_ms") == 0) {
        *handled = 1;
        if (argc != 1 || args[0].kind != TYPE_INT || args[0].as.int_val < 0) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "time_sleep_ms expects non-negative int");
            return -1;
        }
        int64_t ms = args[0].as.int_val;
#ifdef _WIN32
        Sleep((DWORD)ms);
#else
        struct timespec req;
        req.tv_sec = (time_t)(ms / 1000);
        req.tv_nsec = (long)((ms % 1000) * 1000000L);
        nanosleep(&req, NULL);
#endif
        *out = value_void();
        return 0;
    }
    if (strcmp(name, "date_format") == 0) {
        *handled = 1;
        if (argc != 2 || args[0].kind != TYPE_INT || args[1].kind != TYPE_STRING) {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "date_format expects (timestamp_ms: int, fmt: string)");
            return -1;
        }
        const char *fmt = args[1].as.str->data;
        if (fmt[0] == '\0') {
            diag_set(err, DIAG_TYPE, ctx->current_file, line, col, "date_format format cannot be empty");
            return -1;
        }
        time_t sec = (time_t)(args[0].as.int_val / 1000);
        struct tm *tm_info = gmtime(&sec);
        if (!tm_info) { diag_set(err, DIAG_RUNTIME, ctx->current_file, line, col, "invalid timestamp"); return -1; }
        char buf[128];
        size_t n = strftime(buf, sizeof(buf), fmt, tm_info);
        *out = value_string(buf, n);
        return 0;
    }
    return 0;
}
