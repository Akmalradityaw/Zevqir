#include "lexer.h"

#include <ctype.h>
#include <string.h>

void lexer_init(Lexer *lexer, const char *source) {
    lexer->source = source;
    lexer->start = source;
    lexer->current = source;
    lexer->line = 1;
    lexer->col = 1;
    lexer->start_line = 1;
    lexer->start_col = 1;
}

static int at_end(const Lexer *lx) {
    return *lx->current == '\0';
}

static char peek(const Lexer *lx) {
    return *lx->current;
}

static char peek_next(const Lexer *lx) {
    return at_end(lx) ? '\0' : lx->current[1];
}

static char advance(Lexer *lx) {
    char c = *lx->current++;
    if (c == '\n') {
        lx->line++;
        lx->col = 1;
    } else {
        lx->col++;
    }
    return c;
}

static int match(Lexer *lx, char expected) {
    if (at_end(lx) || *lx->current != expected) {
        return 0;
    }
    advance(lx);
    return 1;
}

static Token make_token(const Lexer *lx, TokenType type) {
    Token t;
    t.type = type;
    t.start = lx->start;
    t.length = (size_t)(lx->current - lx->start);
    t.line = lx->start_line;
    t.col = lx->start_col;
    return t;
}

static Token error_token(const Lexer *lx, const char *msg) {
    Token t;
    t.type = TOKEN_ERROR;
    t.start = msg;
    t.length = strlen(msg);
    t.line = lx->start_line;
    t.col = lx->start_col;
    return t;
}

static int skip_ws_and_comments(Lexer *lx, Token *err_out) {
    for (;;) {
        char c = peek(lx);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance(lx);
        } else if (c == '/' && peek_next(lx) == '/') {
            while (!at_end(lx) && peek(lx) != '\n') {
                advance(lx);
            }
        } else if (c == '/' && peek_next(lx) == '*') {
            lx->start_line = lx->line;
            lx->start_col = lx->col;
            advance(lx);
            advance(lx);
            int closed = 0;
            while (!at_end(lx)) {
                if (peek(lx) == '*' && peek_next(lx) == '/') {
                    advance(lx);
                    advance(lx);
                    closed = 1;
                    break;
                }
                advance(lx);
            }
            if (!closed) {
                *err_out = error_token(lx, "unterminated block comment");
                return -1;
            }
        } else {
            return 0;
        }
    }
}

static int is_valid_escape(char c) {
    return c == 'n' || c == 'r' || c == 't' || c == '\\' || c == '"' || c == '\'' || c == '0';
}

static Token scan_string(Lexer *lx) {
    while (!at_end(lx) && peek(lx) != '"') {
        char c = peek(lx);
        if (c == '\n') {
            return error_token(lx, "unterminated string literal");
        }
        if (c == '\\') {
            advance(lx);
            if (at_end(lx) || !is_valid_escape(peek(lx))) {
                return error_token(lx, "invalid escape sequence in string");
            }
        }
        advance(lx);
    }
    if (at_end(lx)) {
        return error_token(lx, "unterminated string literal");
    }
    advance(lx);
    return make_token(lx, TOKEN_STRING);
}

static Token scan_char(Lexer *lx) {
    if (at_end(lx) || peek(lx) == '\'' || peek(lx) == '\n') {
        return error_token(lx, "empty or unterminated char literal");
    }
    if (peek(lx) == '\\') {
        advance(lx);
        if (at_end(lx) || !is_valid_escape(peek(lx))) {
            return error_token(lx, "invalid escape sequence in char");
        }
    }
    advance(lx);
    if (at_end(lx) || peek(lx) != '\'') {
        return error_token(lx, "char literal must contain exactly one character");
    }
    advance(lx);
    return make_token(lx, TOKEN_CHAR);
}

static Token scan_number(Lexer *lx) {
    while (isdigit((unsigned char)peek(lx))) {
        advance(lx);
    }
    if (peek(lx) == '.') {
        if (!isdigit((unsigned char)peek_next(lx))) {
            return error_token(lx, "malformed float literal: expected digit after '.'");
        }
        advance(lx);
        while (isdigit((unsigned char)peek(lx))) {
            advance(lx);
        }
        return make_token(lx, TOKEN_FLOAT);
    }
    return make_token(lx, TOKEN_INT);
}

static TokenType keyword_type(const char *s, size_t len) {
    struct Kw { const char *name; size_t len; TokenType type; };
    static const struct Kw kws[] = {
        {"let", 3, TOKEN_LET}, {"const", 5, TOKEN_CONST}, {"fn", 2, TOKEN_FN},
        {"return", 6, TOKEN_RETURN}, {"if", 2, TOKEN_IF}, {"else", 4, TOKEN_ELSE},
        {"switch", 6, TOKEN_SWITCH}, {"case", 4, TOKEN_CASE}, {"default", 7, TOKEN_DEFAULT},
        {"for", 3, TOKEN_FOR}, {"while", 5, TOKEN_WHILE}, {"do", 2, TOKEN_DO},
        {"break", 5, TOKEN_BREAK}, {"continue", 8, TOKEN_CONTINUE},
        {"try", 3, TOKEN_TRY}, {"catch", 5, TOKEN_CATCH}, {"finally", 7, TOKEN_FINALLY},
        {"throw", 5, TOKEN_THROW}, {"struct", 6, TOKEN_STRUCT}, {"import", 6, TOKEN_IMPORT},
        {"as", 2, TOKEN_AS}, {"true", 4, TOKEN_TRUE}, {"false", 5, TOKEN_FALSE},
        {"null", 4, TOKEN_NULL}
    };
    for (size_t i = 0; i < sizeof(kws) / sizeof(kws[0]); i++) {
        if (kws[i].len == len && memcmp(kws[i].name, s, len) == 0) {
            return kws[i].type;
        }
    }
    return TOKEN_IDENT;
}

static Token scan_ident(Lexer *lx) {
    while (isalnum((unsigned char)peek(lx)) || peek(lx) == '_') {
        advance(lx);
    }
    size_t len = (size_t)(lx->current - lx->start);
    return make_token(lx, keyword_type(lx->start, len));
}

Token lexer_next(Lexer *lexer) {
    Token err;
    if (skip_ws_and_comments(lexer, &err) != 0) {
        return err;
    }
    lexer->start = lexer->current;
    lexer->start_line = lexer->line;
    lexer->start_col = lexer->col;
    if (at_end(lexer)) {
        return make_token(lexer, TOKEN_EOF);
    }

    char c = advance(lexer);
    if (isalpha((unsigned char)c) || c == '_') return scan_ident(lexer);
    if (isdigit((unsigned char)c)) return scan_number(lexer);

    switch (c) {
        case '(': return make_token(lexer, TOKEN_LPAREN);
        case ')': return make_token(lexer, TOKEN_RPAREN);
        case '{': return make_token(lexer, TOKEN_LBRACE);
        case '}': return make_token(lexer, TOKEN_RBRACE);
        case '[': return make_token(lexer, TOKEN_LBRACKET);
        case ']': return make_token(lexer, TOKEN_RBRACKET);
        case ',': return make_token(lexer, TOKEN_COMMA);
        case '.': return make_token(lexer, TOKEN_DOT);
        case ':': return make_token(lexer, TOKEN_COLON);
        case ';': return make_token(lexer, TOKEN_SEMI);
        case '?': return make_token(lexer, TOKEN_QUESTION);
        case '+': return make_token(lexer, match(lexer, '=') ? TOKEN_PLUS_EQ : TOKEN_PLUS);
        case '-':
            if (match(lexer, '>')) return make_token(lexer, TOKEN_ARROW);
            return make_token(lexer, match(lexer, '=') ? TOKEN_MINUS_EQ : TOKEN_MINUS);
        case '*': return make_token(lexer, match(lexer, '=') ? TOKEN_STAR_EQ : TOKEN_STAR);
        case '/': return make_token(lexer, match(lexer, '=') ? TOKEN_SLASH_EQ : TOKEN_SLASH);
        case '%': return make_token(lexer, match(lexer, '=') ? TOKEN_PERCENT_EQ : TOKEN_PERCENT);
        case '!': return make_token(lexer, match(lexer, '=') ? TOKEN_NEQ : TOKEN_BANG);
        case '=': return make_token(lexer, match(lexer, '=') ? TOKEN_EQ : TOKEN_ASSIGN);
        case '<': return make_token(lexer, match(lexer, '=') ? TOKEN_LTE : TOKEN_LT);
        case '>': return make_token(lexer, match(lexer, '=') ? TOKEN_GTE : TOKEN_GT);
        case '&':
            if (match(lexer, '&')) return make_token(lexer, TOKEN_AND);
            return error_token(lexer, "unexpected character '&' (did you mean '&&'?)");
        case '|':
            if (match(lexer, '|')) return make_token(lexer, TOKEN_OR);
            return error_token(lexer, "unexpected character '|' (did you mean '||'?)");
        case '"': return scan_string(lexer);
        case '\'': return scan_char(lexer);
        default: return error_token(lexer, "unexpected character");
    }
}
