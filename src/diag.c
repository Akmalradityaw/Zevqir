#include "diag.h"
#include "cli.h"

#include <stdarg.h>
#include <string.h>

void diag_clear(Diagnostic *d) {
    if (d == NULL) {
        return;
    }
    memset(d, 0, sizeof(*d));
}

void diag_set(Diagnostic *d, DiagKind kind, const char *file, int line, int col, const char *fmt, ...) {
    if (d == NULL) {
        return;
    }
    d->kind = kind;
    if (file != NULL && file[0] != '\0') {
        size_t fl = strlen(file);
        if (fl >= sizeof(d->file)) fl = sizeof(d->file) - 1;
        memcpy(d->file, file, fl);
        d->file[fl] = '\0';
    } else {
        d->file[0] = '\0';
    }
    d->line = line;
    d->col = col;
    if (fmt == NULL) {
        d->message[0] = '\0';
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(d->message, sizeof(d->message), fmt, ap);
    va_end(ap);
    if (n < 0) {
        d->message[0] = '\0';
    }
}

const char *diag_kind_name(DiagKind kind) {
    switch (kind) {
        case DIAG_IO: return "IO";
        case DIAG_SYNTAX: return "SYNTAX";
        case DIAG_TYPE: return "TYPE";
        case DIAG_RUNTIME: return "RUNTIME";
        case DIAG_NONE:
        default: return "OK";
    }
}

int diag_exit_code(DiagKind kind) {
    switch (kind) {
        case DIAG_IO: return EXIT_IO;
        case DIAG_SYNTAX: return EXIT_SYNTAX;
        case DIAG_TYPE: return EXIT_TYPE;
        case DIAG_RUNTIME: return EXIT_RUNTIME;
        case DIAG_NONE:
        default: return EXIT_OK;
    }
}

static void print_source_line(FILE *stream, const char *source, int target_line, int target_col) {
    if (source == NULL || target_line <= 0) {
        return;
    }
    int cur_line = 1;
    const char *p = source;
    while (*p != '\0' && cur_line < target_line) {
        if (*p == '\n') {
            cur_line++;
        }
        p++;
    }
    if (cur_line != target_line) {
        return;
    }
    const char *end = p;
    while (*end != '\0' && *end != '\n' && *end != '\r') {
        end++;
    }
    size_t len = (size_t)(end - p);
    fprintf(stream, "  %d | %.*s\n", target_line, (int)len, p);
    int col = (target_col > 0) ? target_col : 1;
    fprintf(stream, "    | ");
    for (int i = 1; i < col; i++) {
        fputc(' ', stream);
    }
    fputc('^', stream);
    fputc('\n', stream);
}

void diag_print(FILE *stream, const Diagnostic *d, const char *source) {
    if (stream == NULL || d == NULL || d->kind == DIAG_NONE) {
        return;
    }
    const char *file = (d->file[0] != '\0') ? d->file : "<input>";
    if (d->line > 0 && d->col > 0) {
        fprintf(stream, "[ERR] %s:%d:%d: [%s] %s\n",
                file, d->line, d->col, diag_kind_name(d->kind), d->message);
    } else if (d->line > 0) {
        fprintf(stream, "[ERR] %s:%d: [%s] %s\n",
                file, d->line, diag_kind_name(d->kind), d->message);
    } else {
        fprintf(stream, "[ERR] %s: [%s] %s\n",
                file, diag_kind_name(d->kind), d->message);
    }
    print_source_line(stream, source, d->line, d->col);
}
