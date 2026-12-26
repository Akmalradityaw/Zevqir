#include "lexer.h"

const char *token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_EOF: return "TOKEN_EOF";
        case TOKEN_ERROR: return "TOKEN_ERROR";
        case TOKEN_IDENT: return "TOKEN_IDENT";
        case TOKEN_INT: return "TOKEN_INT";
        case TOKEN_FLOAT: return "TOKEN_FLOAT";
        case TOKEN_STRING: return "TOKEN_STRING";
        case TOKEN_CHAR: return "TOKEN_CHAR";
        case TOKEN_LET: return "TOKEN_LET";
        case TOKEN_CONST: return "TOKEN_CONST";
        case TOKEN_FN: return "TOKEN_FN";
        case TOKEN_RETURN: return "TOKEN_RETURN";
        case TOKEN_IF: return "TOKEN_IF";
        case TOKEN_ELSE: return "TOKEN_ELSE";
        case TOKEN_SWITCH: return "TOKEN_SWITCH";
        case TOKEN_CASE: return "TOKEN_CASE";
        case TOKEN_DEFAULT: return "TOKEN_DEFAULT";
        case TOKEN_FOR: return "TOKEN_FOR";
        case TOKEN_WHILE: return "TOKEN_WHILE";
        case TOKEN_DO: return "TOKEN_DO";
        case TOKEN_BREAK: return "TOKEN_BREAK";
        case TOKEN_CONTINUE: return "TOKEN_CONTINUE";
        case TOKEN_TRY: return "TOKEN_TRY";
        case TOKEN_CATCH: return "TOKEN_CATCH";
        case TOKEN_FINALLY: return "TOKEN_FINALLY";
        case TOKEN_THROW: return "TOKEN_THROW";
        case TOKEN_STRUCT: return "TOKEN_STRUCT";
        case TOKEN_IMPORT: return "TOKEN_IMPORT";
        case TOKEN_AS: return "TOKEN_AS";
        case TOKEN_TRUE: return "TOKEN_TRUE";
        case TOKEN_FALSE: return "TOKEN_FALSE";
        case TOKEN_NULL: return "TOKEN_NULL";
        case TOKEN_LPAREN: return "TOKEN_LPAREN";
        case TOKEN_RPAREN: return "TOKEN_RPAREN";
        case TOKEN_LBRACE: return "TOKEN_LBRACE";
        case TOKEN_RBRACE: return "TOKEN_RBRACE";
        case TOKEN_LBRACKET: return "TOKEN_LBRACKET";
        case TOKEN_RBRACKET: return "TOKEN_RBRACKET";
        case TOKEN_COMMA: return "TOKEN_COMMA";
        case TOKEN_DOT: return "TOKEN_DOT";
        case TOKEN_COLON: return "TOKEN_COLON";
        case TOKEN_SEMI: return "TOKEN_SEMI";
        case TOKEN_QUESTION: return "TOKEN_QUESTION";
        case TOKEN_PLUS: return "TOKEN_PLUS";
        case TOKEN_MINUS: return "TOKEN_MINUS";
        case TOKEN_STAR: return "TOKEN_STAR";
        case TOKEN_SLASH: return "TOKEN_SLASH";
        case TOKEN_PERCENT: return "TOKEN_PERCENT";
        case TOKEN_BANG: return "TOKEN_BANG";
        case TOKEN_ASSIGN: return "TOKEN_ASSIGN";
        case TOKEN_PLUS_EQ: return "TOKEN_PLUS_EQ";
        case TOKEN_MINUS_EQ: return "TOKEN_MINUS_EQ";
        case TOKEN_STAR_EQ: return "TOKEN_STAR_EQ";
        case TOKEN_SLASH_EQ: return "TOKEN_SLASH_EQ";
        case TOKEN_PERCENT_EQ: return "TOKEN_PERCENT_EQ";
        case TOKEN_EQ: return "TOKEN_EQ";
        case TOKEN_NEQ: return "TOKEN_NEQ";
        case TOKEN_LT: return "TOKEN_LT";
        case TOKEN_LTE: return "TOKEN_LTE";
        case TOKEN_GT: return "TOKEN_GT";
        case TOKEN_GTE: return "TOKEN_GTE";
        case TOKEN_AND: return "TOKEN_AND";
        case TOKEN_OR: return "TOKEN_OR";
        case TOKEN_ARROW: return "TOKEN_ARROW";
        default: return "TOKEN_UNKNOWN";
    }
}

int token_dump_stream(const SourceBuffer *buf, FILE *out, Diagnostic *err) {
    if (buf == NULL || buf->data == NULL || out == NULL) {
        return -1;
    }
    Lexer lx;
    lexer_init(&lx, buf->data);
    for (;;) {
        Token t = lexer_next(&lx);
        if (t.type == TOKEN_ERROR) {
            diag_set(err, DIAG_SYNTAX, buf->path, t.line, t.col, "%.*s", (int)t.length, t.start);
            return -1;
        }
        if (t.type == TOKEN_EOF) {
            fprintf(out, "%d:%d  %-15s \"\"\n", t.line, t.col, token_type_name(t.type));
            break;
        }
        fprintf(out, "%d:%d  %-15s %.*s\n", t.line, t.col, token_type_name(t.type), (int)t.length, t.start);
    }
    return 0;
}
