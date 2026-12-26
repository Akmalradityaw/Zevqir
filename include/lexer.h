#ifndef ZEVQIR_LEXER_H
#define ZEVQIR_LEXER_H

#include <stdio.h>
#include "diag.h"
#include "file_loader.h"
#include "token.h"

typedef struct {
    const char *source;
    const char *start;
    const char *current;
    int line;
    int col;
    int start_line;
    int start_col;
} Lexer;

void lexer_init(Lexer *lexer, const char *source);
Token lexer_next(Lexer *lexer);
int token_dump_stream(const SourceBuffer *buf, FILE *out, Diagnostic *err);

#endif /* ZEVQIR_LEXER_H */
