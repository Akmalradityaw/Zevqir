#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

typedef struct {
    char method[16];
    char *path;
    char *json_body;
} RouteEntry;

typedef struct {
    int port;
    RouteEntry *routes;
    size_t route_count;
    size_t route_capacity;
    char error_msg[256];
    int error_line;
} ZevqirProgram;

void program_init(ZevqirProgram *prog);
void program_free(ZevqirProgram *prog);
int parse_program(const char *source, ZevqirProgram *prog);

#endif
