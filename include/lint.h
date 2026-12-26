#ifndef ZEVQIR_LINT_H
#define ZEVQIR_LINT_H

#include <stddef.h>
#include <stdio.h>
#include "ast.h"

typedef struct {
    const char *code;
    const char *file;
    int line;
    int col;
    char message[160];
} LintItem;

typedef struct {
    LintItem *items;
    size_t count;
    size_t cap;
} LintList;

void lint_list_free(LintList *list);
void lint_program(const AstProgram *prog, const char *file, LintList *out);
void lint_print_text(FILE *stream, const LintList *list);
void lint_print_json(FILE *stream, const LintList *list);

#endif /* ZEVQIR_LINT_H */
