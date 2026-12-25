#include <stdio.h>
#include "../compiler/parser.h"

static void run_test(const char *title, const char *src) {
    ZevqirProgram prog;
    printf("=== %s ===\n", title);
    if (parse_program(src, &prog) != 0) {
        printf("[ERROR L%d] %s\n\n", prog.error_line, prog.error_msg);
        program_free(&prog);
        return;
    }

    printf("Port  : %d\n", prog.port);
    printf("Routes: %zu\n", prog.route_count);
    for (size_t i = 0; i < prog.route_count; i++) {
        printf("  [%zu] %s -> %s\n", i, prog.routes[i].path, prog.routes[i].json_body);
    }
    printf("\n");
    program_free(&prog);
}

int main(void) {
    const char *ok_src =
        "serve 9090\n"
        "route \"/health\" {\n"
        "    return { ok: true, engine: \"Zevqir\" }\n"
        "}\n"
        "route \"/about\" {\n"
        "    return \"Hexaverse C11\"\n"
        "}\n";

    const char *err_port =
        "serve 99999\n";

    const char *err_brace =
        "serve 8080\n"
        "route \"/broken\" {\n"
        "    return { ok: true }\n";

    run_test("Kasus Valid (Multi Route)", ok_src);
    run_test("Kasus Error (Port Invalid)", err_port);
    run_test("Kasus Error (Kurang Kurung Tutup)", err_brace);
    return 0;
}
