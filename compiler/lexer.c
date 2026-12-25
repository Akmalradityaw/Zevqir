#include "lexer.h"
#include <ctype.h>
#include <string.h>

void lexer_init(Lexer *lexer, const char *source) {
    lexer->start = source;
    lexer->current = source;
    lexer->line = 1;
}

static int is_at_end(const Lexer *lexer) {
    return *lexer->current == '\0';
}

static char advance(Lexer *lexer) {
    lexer->current++;
    return lexer->current[-1];
}

static char peek(const Lexer *lexer) {
    return *lexer->current;
}

static void skip_whitespace(Lexer *lexer) {
    for (;;) {
        char c = peek(lexer);
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                advance(lexer);
                break;
            case '\n':
                lexer->line++;
                advance(lexer);
                break;
            case '#':
                while (peek(lexer) != '\n' && !is_at_end(lexer)) {
                    advance(lexer);
                }
                break;
            default:
                return;
        }
    }
}

static Token make_token(const Lexer *lexer, TokenType type) {
    Token t;
    t.type = type;
    t.start = lexer->start;
    t.length = (size_t)(lexer->current - lexer->start);
    t.line = lexer->line;
    return t;
}

static Token error_token(const Lexer *lexer, const char *msg) {
    Token t;
    t.type = TOKEN_ERROR;
    t.start = msg;
    t.length = strlen(msg);
    t.line = lexer->line;
    return t;
}

static TokenType check_keyword(const char *start, size_t len) {
    if (len == 5 && memcmp(start, "serve", 5) == 0) return TOKEN_SERVE;
    if (len == 5 && memcmp(start, "route", 5) == 0) return TOKEN_ROUTE;
    if (len == 6 && memcmp(start, "return", 6) == 0) return TOKEN_RETURN;
    if (len == 4 && memcmp(start, "true", 4) == 0) return TOKEN_TRUE;
    if (len == 5 && memcmp(start, "false", 5) == 0) return TOKEN_FALSE;
    return TOKEN_IDENT;
}

static Token read_string(Lexer *lexer) {
    while (peek(lexer) != '"' && !is_at_end(lexer)) {
        if (peek(lexer) == '\n') lexer->line++;
        advance(lexer);
    }
    if (is_at_end(lexer)) {
        return error_token(lexer, "String tidak ditutup.");
    }
    advance(lexer);
    Token t = make_token(lexer, TOKEN_STRING);
    t.start += 1;
    t.length -= 2;
    return t;
}

static Token read_number(Lexer *lexer) {
    while (isdigit((unsigned char)peek(lexer))) {
        advance(lexer);
    }
    return make_token(lexer, TOKEN_NUMBER);
}

static Token read_ident(Lexer *lexer) {
    while (isalnum((unsigned char)peek(lexer)) || peek(lexer) == '_') {
        advance(lexer);
    }
    size_t len = (size_t)(lexer->current - lexer->start);
    return make_token(lexer, check_keyword(lexer->start, len));
}

Token lexer_next_token(Lexer *lexer) {
    skip_whitespace(lexer);
    lexer->start = lexer->current;

    if (is_at_end(lexer)) {
        return make_token(lexer, TOKEN_EOF);
    }

    char c = advance(lexer);
    if (isalpha((unsigned char)c) || c == '_') return read_ident(lexer);
    if (isdigit((unsigned char)c)) return read_number(lexer);

    switch (c) {
        case '{': return make_token(lexer, TOKEN_LBRACE);
        case '}': return make_token(lexer, TOKEN_RBRACE);
        case '[': return make_token(lexer, TOKEN_LBRACKET);
        case ']': return make_token(lexer, TOKEN_RBRACKET);
        case ':': return make_token(lexer, TOKEN_COLON);
        case ',': return make_token(lexer, TOKEN_COMMA);
        case '"': return read_string(lexer);
        default:  return error_token(lexer, "Karakter tidak dikenal.");
    }
}
