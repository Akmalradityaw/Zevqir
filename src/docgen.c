#include "diag.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int docgen_source(const char *source, const char *path, FILE *out, Diagnostic *err) {
    if (!source || !out) { diag_set(err, DIAG_IO, path, 0, 0, "invalid docgen input"); return -1; }
    fprintf(out, "# API Reference: `%s`\n\n", path ? path : "<input>");
    char docbuf[2048];
    size_t dlen = 0;
    int items = 0;
    const char *p = source;
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        while (len > 0 && p[len - 1] == '\r') len--;
        const char *t = p;
        size_t tl = len;
        while (tl > 0 && (*t == ' ' || *t == '\t')) { t++; tl--; }
        if (tl >= 3 && memcmp(t, "///", 3) == 0) {
            const char *txt = t + 3;
            size_t txtl = tl - 3;
            if (txtl > 0 && *txt == ' ') { txt++; txtl--; }
            if (dlen + txtl + 2 < sizeof(docbuf)) {
                memcpy(docbuf + dlen, txt, txtl);
                dlen += txtl;
                docbuf[dlen++] = '\n';
                docbuf[dlen] = '\0';
            }
        } else if ((tl >= 3 && memcmp(t, "fn ", 3) == 0) || (tl >= 7 && memcmp(t, "struct ", 7) == 0)) {
            const char *brace = memchr(t, '{', tl);
            size_t sigl = brace ? (size_t)(brace - t) : tl;
            while (sigl > 0 && (t[sigl - 1] == ' ' || t[sigl - 1] == '\t')) sigl--;
            fprintf(out, "## `%.*s`\n\n", (int)sigl, t);
            if (dlen > 0) fprintf(out, "%s\n", docbuf);
            items++;
            dlen = 0; docbuf[0] = '\0';
        } else if (tl > 0) {
            dlen = 0; docbuf[0] = '\0';
        }
        p = eol ? eol + 1 : p + len;
    }
    if (items == 0) fprintf(out, "_No documented functions or structs found._\n");
    return items;
}
