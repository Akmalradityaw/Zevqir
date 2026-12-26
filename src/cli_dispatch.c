#include "cli.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

static void d_err(CliOptions *out, const char *fmt, const char *arg) {
    if (arg) snprintf(out->error, sizeof(out->error), fmt, arg);
    else snprintf(out->error, sizeof(out->error), "%s", fmt);
}

int cli_dispatch_subcmd(int argc, char **argv, CliOptions *out, int *handled) {
    const char *a1 = argv[1];
    *handled = 0;

    if (strcmp(a1, "init") == 0) {
        *handled = 1;
        out->cmd = CLI_CMD_INIT;
        out->input_path = (argc >= 3) ? argv[2] : "zevqir_app";
        return EXIT_OK;
    }
    if (strcmp(a1, "add") == 0) {
        *handled = 1;
        if (argc < 3 || argv[2][0] == '\0') { d_err(out, "missing package name for 'add'", NULL); return EXIT_USAGE; }
        out->cmd = CLI_CMD_ADD;
        out->pkg_name = argv[2];
        for (int i = 3; i < argc; i++) {
            if (strcmp(argv[i], "--path") == 0 && i + 1 < argc) out->pkg_path = argv[++i];
            else { d_err(out, "Unknown option for 'add': %s", argv[i]); return EXIT_USAGE; }
        }
        return EXIT_OK;
    }
    if (strcmp(a1, "install") == 0) {
        *handled = 1;
        out->cmd = CLI_CMD_INSTALL;
        return EXIT_OK;
    }
    if (strcmp(a1, "pkg") == 0) {
        *handled = 1;
        if (argc >= 3 && strcmp(argv[2], "list") == 0) { out->cmd = CLI_CMD_PKG_LIST; return EXIT_OK; }
        d_err(out, "usage: zevqir pkg list", NULL);
        return EXIT_USAGE;
    }
    if (strcmp(a1, "doc") == 0) {
        *handled = 1;
        if (argc < 3 || argv[2][0] == '\0') { d_err(out, "missing source file for 'doc'", NULL); return EXIT_USAGE; }
        out->cmd = CLI_CMD_DOC;
        out->input_path = argv[2];
        for (int i = 3; i < argc; i++) {
            if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) out->output_path = argv[++i];
            else { d_err(out, "Unknown option for 'doc': %s", argv[i]); return EXIT_USAGE; }
        }
        return EXIT_OK;
    }
    if (strcmp(a1, "run") == 0 || strcmp(a1, "check") == 0 ||
        strcmp(a1, "test") == 0 || strcmp(a1, "fmt") == 0 ||
        strcmp(a1, "compile") == 0) {
        *handled = 1;
        if (strcmp(a1, "run") == 0) out->cmd = CLI_CMD_RUN;
        else if (strcmp(a1, "check") == 0) out->cmd = CLI_CMD_CHECK;
        else if (strcmp(a1, "test") == 0) out->cmd = CLI_CMD_TEST;
        else if (strcmp(a1, "compile") == 0) out->cmd = CLI_CMD_COMPILE;
        else out->cmd = CLI_CMD_FMT;
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--debug") == 0) out->http_debug = 1;
            else if (strcmp(argv[i], "--vm") == 0) out->use_vm = 1;
            else if (strcmp(argv[i], "--json") == 0) out->json_output = 1;
            else if (strcmp(argv[i], "--deny-warnings") == 0) out->deny_warnings = 1;
            else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) out->output_path = argv[++i];
            else if (strcmp(argv[i], "--max-steps") == 0 && i + 1 < argc) {
                errno = 0;
                char *end = NULL;
                unsigned long long v = strtoull(argv[++i], &end, 10);
                if (errno == ERANGE || !end || *end != '\0') {
                    d_err(out, "invalid --max-steps value: %s", argv[i]);
                    return EXIT_USAGE;
                }
                out->max_steps = (uint64_t)v;
            } else if (!out->input_path && (strcmp(argv[i], "-") == 0 || argv[i][0] != '-')) {
                out->input_path = argv[i];
            } else {
                d_err(out, "Unknown option: %s", argv[i]);
                return EXIT_USAGE;
            }
        }
        if (!out->input_path || out->input_path[0] == '\0') {
            d_err(out, "missing source file path for '%s'", a1);
            return EXIT_USAGE;
        }
        return EXIT_OK;
    }
    return EXIT_OK;
}
