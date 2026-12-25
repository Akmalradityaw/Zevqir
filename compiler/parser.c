#include "parser.h"
#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    Lexer lexer;
    Token current;
    Token previous;
    int had_error;
} Parser;

static void set_error(ZevqirProgram *prog, int line, const char *msg) {
    if (prog->error_msg[0] == '\0') {
        prog->error_line = line;
        snprintf(prog->error_msg, sizeof(prog->error_msg), "%s", msg);
    }
}

static void advance(Parser *p, ZevqirProgram *prog) {
    p->previous = p->current;
    for (;;) {
        p->current = lexer_next_token(&p->lexer);
        if (p->current.type != TOKEN_ERROR) {
            break;
        }
        p->had_error = 1;
        set_error(prog, p->current.line, "Token tidak valid dari lexer");
        break;
    }
}

static int consume(Parser *p, TokenType expected, const char *msg, ZevqirProgram *prog) {
    if (p->current.type == expected) {
        advance(p, prog);
        return 1;
    }
    p->had_error = 1;
    set_error(prog, p->current.line, msg);
    return 0;
}

static char *dup_slice(const char *start, size_t len) {
    char *out = (char *)malloc(len + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, start, len);
    out[len] = '\0';
    return out;
}

static int add_route(ZevqirProgram *prog, const char *method,
                     const char *path, size_t path_len,
                     const char *json, size_t json_len) {
    if (prog->route_count >= prog->route_capacity) {
        size_t new_cap = (prog->route_capacity == 0) ? 4 : prog->route_capacity * 2;
        RouteEntry *tmp = (RouteEntry *)realloc(prog->routes, new_cap * sizeof(RouteEntry));
        if (!tmp) {
            set_error(prog, 0, "Gagal alokasi memori untuk route table");
            return 0;
        }
        prog->routes = tmp;
        prog->route_capacity = new_cap;
    }

    char *p_copy = dup_slice(path, path_len);
    char *j_copy = dup_slice(json, json_len);
    if (!p_copy || !j_copy) {
        free(p_copy);
        free(j_copy);
        set_error(prog, 0, "Gagal duplikasi string route");
        return 0;
    }

    snprintf(prog->routes[prog->route_count].method,
             sizeof(prog->routes[prog->route_count].method), "%s", method);
    prog->routes[prog->route_count].path = p_copy;
    prog->routes[prog->route_count].json_body = j_copy;
    prog->route_count++;
    return 1;
}

static int parse_serve(Parser *p, ZevqirProgram *prog) {
    if (!consume(p, TOKEN_NUMBER, "Harus ada angka port setelah 'serve'", prog)) {
        return 0;
    }

    char num_buf[16];
    size_t n = p->previous.length;
    if (n >= sizeof(num_buf)) {
        set_error(prog, p->previous.line, "Angka port terlalu panjang");
        return 0;
    }
    memcpy(num_buf, p->previous.start, n);
    num_buf[n] = '\0';

    int port = atoi(num_buf);
    if (port <= 0 || port > 65535) {
        set_error(prog, p->previous.line, "Port harus di antara 1 sampai 65535");
        return 0;
    }
    prog->port = port;
    return 1;
}

static int parse_route(Parser *p, ZevqirProgram *prog) {
    /* Method opsional setelah 'route'; selain itu default GET */
    char method[16] = "GET";
    if (p->current.type == TOKEN_IDENT) {
        size_t mlen = p->current.length < sizeof(method) - 1 ? p->current.length : sizeof(method) - 1;
        memcpy(method, p->current.start, mlen);
        method[mlen] = '\0';
        advance(p, prog);
    }

    if (!consume(p, TOKEN_STRING, "Harus ada path string setelah 'route'", prog)) {
        return 0;
    }

    const char *path_start = p->previous.start;
    size_t path_len = p->previous.length;
    if (path_len >= 2 && path_start[0] == '"' && path_start[path_len - 1] == '"') {
        path_start++;
        path_len -= 2;
    }

    if (!consume(p, TOKEN_LBRACE, "Diharapkan '{' setelah path route", prog)) {
        return 0;
    }

    if (!consume(p, TOKEN_RETURN, "Diharapkan 'return' di dalam blok route", prog)) {
        return 0;
    }

    /* Tangkap isi objek/string return sampai '}' penutup blok return atau route */
    const char *body_start = p->current.start;
    int brace_depth = 0;

    if (p->current.type == TOKEN_LBRACE) {
        brace_depth = 1;
        advance(p, prog);
        while (p->current.type != TOKEN_EOF && p->current.type != TOKEN_ERROR && brace_depth > 0) {
            if (p->current.type == TOKEN_LBRACE) {
                brace_depth++;
            } else if (p->current.type == TOKEN_RBRACE) {
                brace_depth--;
            }
            advance(p, prog);
        }
        if (brace_depth != 0) {
            set_error(prog, p->current.line, "Blok objek return tidak ditutup dengan '}'");
            return 0;
        }
        size_t body_len = (size_t)((p->previous.start + p->previous.length) - body_start);
        if (!add_route(prog, method, path_start, path_len, body_start, body_len)) {
            return 0;
        }
    } else if (p->current.type == TOKEN_STRING) {
        const char *str_start = p->current.start;
        size_t str_len = p->current.length;
        advance(p, prog);
        if (!add_route(prog, method, path_start, path_len, str_start, str_len)) {
            return 0;
        }
    } else {
        set_error(prog, p->current.line, "Setelah 'return' harus berupa '{ ... }' atau string");
        return 0;
    }

    if (!consume(p, TOKEN_RBRACE, "Diharapkan '}' untuk menutup blok route", prog)) {
        return 0;
    }
    return 1;
}

void program_init(ZevqirProgram *prog) {
    memset(prog, 0, sizeof(*prog));
    prog->port = 8080;
}

void program_free(ZevqirProgram *prog) {
    for (size_t i = 0; i < prog->route_count; i++) {
        free(prog->routes[i].path);
        free(prog->routes[i].json_body);
    }
    free(prog->routes);
    prog->routes = NULL;
    prog->route_count = 0;
    prog->route_capacity = 0;
}

int parse_program(const char *source, ZevqirProgram *prog) {
    if (!source || !prog) {
        return -1;
    }

    program_init(prog);

    Parser parser;
    memset(&parser, 0, sizeof(parser));
    lexer_init(&parser.lexer, source);
    advance(&parser, prog);

    while (parser.current.type != TOKEN_EOF) {
        if (parser.current.type == TOKEN_SERVE) {
            advance(&parser, prog);
            if (!parse_serve(&parser, prog)) {
                return -1;
            }
        } else if (parser.current.type == TOKEN_ROUTE) {
            advance(&parser, prog);
            if (!parse_route(&parser, prog)) {
                return -1;
            }
        } else if (parser.current.type == TOKEN_ERROR) {
            set_error(prog, parser.current.line, "Token tidak dikenal");
            return -1;
        } else {
            set_error(prog, parser.current.line, "Statement tidak dikenal (gunakan 'serve' atau 'route')");
            return -1;
        }
    }

    return 0;
}
