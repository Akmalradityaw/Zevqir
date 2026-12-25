#define _POSIX_C_SOURCE 200809L
#include "http.h"
#include "../version.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <sys/socket.h>

static void json_escape(const char *src, char *dst, size_t dst_size) {
    if (!dst || dst_size == 0) {
        return;
    }
    size_t j = 0;
    for (size_t i = 0; src && src[i] != '\0' && j + 1 < dst_size; i++) {
        char c = src[i];
        if ((c == '"' || c == '\\') && j + 2 < dst_size) {
            dst[j++] = '\\';
            dst[j++] = c;
        } else if (c == '\n' && j + 2 < dst_size) {
            dst[j++] = '\\';
            dst[j++] = 'n';
        } else if (c == '\r' && j + 2 < dst_size) {
            dst[j++] = '\\';
            dst[j++] = 'r';
        } else if (c == '\t' && j + 2 < dst_size) {
            dst[j++] = '\\';
            dst[j++] = 't';
        } else if ((unsigned char)c >= 0x20) {
            dst[j++] = c;
        }
    }
    dst[j] = '\0';
}

static void send_http_response(
    int client_fd,
    int status,
    const char *status_text,
    const char *extra_headers,
    const char *json_body
) {
    if (!json_body) {
        json_body = "{}";
    }
    if (!extra_headers) {
        extra_headers = "";
    }

    size_t body_len = strlen(json_body);
    char header[512];
    int header_len = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: application/json\r\n"
        "%s"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n\r\n",
        status,
        status_text,
        extra_headers,
        body_len
    );

    if (header_len > 0) {
        (void)write(client_fd, header, (size_t)header_len);
    }
    (void)write(client_fd, json_body, body_len);
}

int http_parse_request(const char *raw, size_t raw_len, HttpRequest *req) {
    if (!raw || !req || raw_len == 0) {
        return -1;
    }

    memset(req, 0, sizeof(*req));

    const char *line_end = strstr(raw, "\r\n");
    if (!line_end) {
        return -1;
    }

    char target[512] = {0};
    if (sscanf(raw, "%15s %511s", req->method, target) != 2) {
        return -1;
    }

    const char *qmark = strchr(target, '?');
    if (qmark) {
        size_t path_len = (size_t)(qmark - target);
        if (path_len >= sizeof(req->path)) {
            path_len = sizeof(req->path) - 1;
        }
        memcpy(req->path, target, path_len);
        req->path[path_len] = '\0';

        strncpy(req->query, qmark + 1, sizeof(req->query) - 1);
        req->query[sizeof(req->query) - 1] = '\0';
    } else {
        strncpy(req->path, target, sizeof(req->path) - 1);
        req->path[sizeof(req->path) - 1] = '\0';
    }

    const char *body_sep = strstr(raw, "\r\n\r\n");
    if (body_sep) {
        req->body = body_sep + 4;
        size_t header_bytes = (size_t)(req->body - raw);
        // shortcut: body = sisa satu read() 4096, header Content-Length diabaikan; upgrade: loop read sesuai Content-Length.
        req->body_len = (raw_len > header_bytes) ? (raw_len - header_bytes) : 0;
    }

    return 0;
}

void http_send_json(int client_fd, int status, const char *status_text, const char *json_body) {
    send_http_response(client_fd, status, status_text, "", json_body);
}

void http_log_request(const char *method, const char *path, int status) {
    printf("[%s] %-6s %s -> %d\n", ZEVQIR_NAME, method ? method : "?", path ? path : "/", status);
    fflush(stdout);
}

static void build_allow_header(
    const HttpRoute *routes,
    size_t route_count,
    const char *path,
    char *out,
    size_t out_size
) {
    char methods[128] = {0};
    size_t used = 0;

    for (size_t i = 0; i < route_count; i++) {
        if (strcmp(path, routes[i].path) != 0) {
            continue;
        }
        const char *m = routes[i].method ? routes[i].method : "GET";
        size_t m_len = strlen(m);
        if (used + m_len + 3 >= sizeof(methods)) {
            break;
        }
        if (used > 0) {
            methods[used++] = ',';
            methods[used++] = ' ';
        }
        memcpy(methods + used, m, m_len);
        used += m_len;
        methods[used] = '\0';
    }

    snprintf(out, out_size, "Allow: %s\r\n", methods);
}

int start_http_server(int port, const HttpRoute *routes, size_t route_count) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(fd);
        return 1;
    }

    if (listen(fd, 16) < 0) {
        perror("listen");
        close(fd);
        return 1;
    }

    printf("[%s v%s] Server aktif di http://localhost:%d (%zu route)\n",
           ZEVQIR_NAME, ZEVQIR_VERSION, port, route_count);
    for (size_t i = 0; i < route_count; i++) {
        printf("  -> %-6s %s\n", routes[i].method ? routes[i].method : "GET", routes[i].path);
    }
    fflush(stdout);

    for (;;) {
        int client = accept(fd, NULL, NULL);
        if (client < 0) {
            continue;
        }

        char buf[4096];
        ssize_t n = read(client, buf, sizeof(buf) - 1);
        if (n <= 0) {
            close(client);
            continue;
        }
        buf[n] = '\0';

        HttpRequest req;
        if (http_parse_request(buf, (size_t)n, &req) != 0) {
            http_send_json(client, 400, "Bad Request", "{\"ok\":false,\"error\":\"bad request\"}");
            http_log_request("INVALID", "-", 400);
            close(client);
            continue;
        }

        if (strcmp(req.path, "/_debug") == 0 &&
            (strcmp(req.method, "GET") == 0 || strcmp(req.method, "POST") == 0)) {
            char escaped_query[512];
            json_escape(req.query, escaped_query, sizeof(escaped_query));

            char json[1024];
            int json_len = snprintf(
                json,
                sizeof(json),
                "{\"ok\":true,\"method\":\"%s\",\"path\":\"%s\",\"query\":\"%s\",\"body_len\":%zu}",
                req.method,
                req.path,
                escaped_query,
                req.body_len
            );

            if (json_len < 0 || (size_t)json_len >= sizeof(json)) {
                http_send_json(client, 500, "Internal Server Error", "{\"ok\":false,\"error\":\"debug buffer overflow\"}");
                http_log_request(req.method, req.path, 500);
            } else {
                http_send_json(client, 200, "OK", json);
                http_log_request(req.method, req.path, 200);
            }
            close(client);
            continue;
        }

        int matched = 0;
        int path_exists = 0;
        for (size_t i = 0; i < route_count; i++) {
            const char *m = routes[i].method ? routes[i].method : "GET";
            if (strcmp(req.path, routes[i].path) == 0) {
                path_exists = 1;
                if (strcmp(req.method, m) == 0) {
                    http_send_json(client, 200, "OK", routes[i].json);
                    if (req.query[0] != '\0') {
                        printf("[%s] %-6s %s?%s -> 200\n", ZEVQIR_NAME, req.method, req.path, req.query);
                    } else if (req.body_len > 0) {
                        printf("[%s] %-6s %s (%zuB body) -> 200\n", ZEVQIR_NAME, req.method, req.path, req.body_len);
                    } else {
                        printf("[%s] %-6s %s -> 200\n", ZEVQIR_NAME, req.method, req.path);
                    }
                    fflush(stdout);
                    matched = 1;
                    break;
                }
            }
        }

        if (!matched) {
            if (path_exists) {
                char allow_hdr[160];
                build_allow_header(routes, route_count, req.path, allow_hdr, sizeof(allow_hdr));
                send_http_response(
                    client,
                    405,
                    "Method Not Allowed",
                    allow_hdr,
                    "{\"ok\":false,\"error\":\"method not allowed\"}"
                );
                http_log_request(req.method, req.path, 405);
            } else {
                http_send_json(client, 404, "Not Found", "{\"ok\":false,\"error\":\"route not found\"}");
                http_log_request(req.method, req.path, 404);
            }
        }

        close(client);
    }

    close(fd);
    return 0;
}
