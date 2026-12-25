#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>

typedef struct {
    char method[16];
    char path[256];
    char query[256];
    const char *body;
    size_t body_len;
} HttpRequest;

typedef struct {
    const char *method;
    const char *path;
    const char *json;
} HttpRoute;

int http_parse_request(const char *raw, size_t raw_len, HttpRequest *req);
void http_send_json(int client_fd, int status, const char *status_text, const char *json_body);
void http_log_request(const char *method, const char *path, int status);
int start_http_server(int port, const HttpRoute *routes, size_t route_count);

#endif
