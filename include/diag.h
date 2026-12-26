#ifndef ZEVQIR_DIAG_H
#define ZEVQIR_DIAG_H

#include <stdio.h>

typedef enum {
    DIAG_NONE = 0,
    DIAG_IO,
    DIAG_SYNTAX,
    DIAG_TYPE,
    DIAG_RUNTIME
} DiagKind;

typedef struct {
    DiagKind kind;
    const char *file;
    int line;
    int col;
    char message[256];
} Diagnostic;

void diag_clear(Diagnostic *d);
void diag_set(Diagnostic *d, DiagKind kind, const char *file, int line, int col, const char *fmt, ...);
const char *diag_kind_name(DiagKind kind);
int diag_exit_code(DiagKind kind);
void diag_print(FILE *stream, const Diagnostic *d, const char *source);

#endif /* ZEVQIR_DIAG_H */
