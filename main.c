#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compiler/parser.h"
#include "runtime/http.h"
#include "version.h"

static char *read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        perror("fopen");
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    long size = ftell(file);
    if (size < 0) {
        fclose(file);
        return NULL;
    }
    rewind(file);

    char *buffer = malloc((size_t)size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, (size_t)size, file);
    fclose(file);

    if (read_bytes != (size_t)size) {
        free(buffer);
        return NULL;
    }

    buffer[size] = '\0';
    return buffer;
}

int main(int argc, char *argv[]) {
    if (argc == 2 && (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0)) {
        printf("%s v%s\n", ZEVQIR_NAME, ZEVQIR_VERSION);
        return 0;
    }

    if (argc < 3 || strcmp(argv[1], "run") != 0) {
        fprintf(stderr, "Pakai: %s run <file.zvk>\n", argv[0]);
        return 1;
    }

    const char *filepath = argv[2];
    char *source = read_file(filepath);
    if (!source) {
        fprintf(stderr, "[%s] Gagal membaca file: %s\n", ZEVQIR_NAME, filepath);
        return 1;
    }

    ZevqirProgram prog;
    if (parse_program(source, &prog) != 0) {
        fprintf(stderr, "[%s] Gagal mem-parse file: %s (baris %d: %s)\n", ZEVQIR_NAME, filepath, prog.error_line, prog.error_msg);
        free(source);
        program_free(&prog);
        return 1;
    }
    // route sudah berupa salinan heap (dup_slice), sumber boleh dibuang sebelum server jalan
    free(source);

    size_t count = prog.route_count;
    HttpRoute *http_routes = malloc(count * sizeof *http_routes);
    if (count > 0 && !http_routes) {
        fprintf(stderr, "[%s] Gagal alokasi route table\n", ZEVQIR_NAME);
        program_free(&prog);
        return 1;
    }

    for (size_t i = 0; i < count; i++) {
        http_routes[i].method = prog.routes[i].method;
        http_routes[i].path = prog.routes[i].path;
        http_routes[i].json = prog.routes[i].json_body;
    }

    printf("[%s] Menjalankan %s (port %d, %zu route)\n", ZEVQIR_NAME, filepath, prog.port, count);
    int rc = start_http_server(prog.port, http_routes, count);

    free(http_routes);
    return rc;
}
