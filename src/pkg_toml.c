#include "pkg.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int pkg_name_is_valid(const char *name) {
    if (!name || name[0] == '\0' || strlen(name) >= 64) return 0;
    for (const unsigned char *p = (const unsigned char *)name; *p; p++) {
        if (!isalnum(*p) && *p != '_' && *p != '-') return 0;
    }
    return 1;
}

static void copy_fit(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    size_t n = src ? strlen(src) : 0;
    if (n >= cap) n = cap - 1;
    if (n > 0) memcpy(dst, src, n);
    dst[n] = '\0';
}

static void trim_ws(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = '\0';
    char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
}

static void unquote(char *s) {
    trim_ws(s);
    size_t n = strlen(s);
    if (n >= 2 && s[0] == '"' && s[n - 1] == '"') {
        memmove(s, s + 1, n - 2);
        s[n - 2] = '\0';
    }
}

void pkg_manifest_free(PkgManifest *m) {
    if (!m) return;
    free(m->deps);
    memset(m, 0, sizeof(*m));
}

int pkg_manifest_load(const char *file, PkgManifest *out, Diagnostic *err) {
    memset(out, 0, sizeof(*out));
    FILE *fp = fopen(file, "rb");
    if (!fp) { diag_set(err, DIAG_IO, file, 0, 0, "cannot open %s", file); return -1; }
    char line[512];
    int sec = 0; /* 1=package, 2=dependencies */
    while (fgets(line, sizeof(line), fp)) {
        char *hash = strchr(line, '#');
        if (hash) *hash = '\0';
        trim_ws(line);
        if (line[0] == '\0') continue;
        if (strcmp(line, "[package]") == 0) { sec = 1; continue; }
        if (strcmp(line, "[dependencies]") == 0) { sec = 2; continue; }
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char key[64], val[320];
        copy_fit(key, sizeof(key), line); trim_ws(key);
        copy_fit(val, sizeof(val), eq + 1); trim_ws(val);
        if (sec == 1) {
            unquote(val);
            if (strcmp(key, "name") == 0) copy_fit(out->name, sizeof(out->name), val);
            else if (strcmp(key, "version") == 0) copy_fit(out->version, sizeof(out->version), val);
            else if (strcmp(key, "entry") == 0) copy_fit(out->entry, sizeof(out->entry), val);
        } else if (sec == 2) {
            if (!pkg_name_is_valid(key)) {
                fclose(fp); pkg_manifest_free(out);
                diag_set(err, DIAG_IO, file, 0, 0, "invalid package name '%s'", key);
                return -1;
            }
            PkgDep *tmp = realloc(out->deps, (out->dep_count + 1) * sizeof(PkgDep));
            if (!tmp) { fclose(fp); pkg_manifest_free(out); return -1; }
            out->deps = tmp;
            PkgDep *d = &out->deps[out->dep_count++];
            memset(d, 0, sizeof(*d));
            copy_fit(d->name, sizeof(d->name), key);
            copy_fit(d->entry, sizeof(d->entry), "main.zvk");
            char *pp = strstr(val, "path");
            if (pp) {
                char *q1 = strchr(pp, '"');
                char *q2 = q1 ? strchr(q1 + 1, '"') : NULL;
                if (q1 && q2 && (size_t)(q2 - q1 - 1) < sizeof(d->path)) {
                    memcpy(d->path, q1 + 1, (size_t)(q2 - q1 - 1));
                    d->path[q2 - q1 - 1] = '\0';
                }
            } else {
                unquote(val);
                copy_fit(d->path, sizeof(d->path), val);
            }
        }
    }
    fclose(fp);
    return 0;
}

int pkg_manifest_save(const char *file, const PkgManifest *m, Diagnostic *err) {
    FILE *fp = fopen(file, "wb");
    if (!fp) { diag_set(err, DIAG_IO, file, 0, 0, "cannot write %s", file); return -1; }
    fprintf(fp, "[package]\nname = \"%s\"\nversion = \"%s\"\nentry = \"%s\"\n\n[dependencies]\n",
            m->name, m->version[0] ? m->version : "0.1.0", m->entry[0] ? m->entry : "src/main.zvk");
    for (size_t i = 0; i < m->dep_count; i++) {
        fprintf(fp, "%s = { path = \"%s\" }\n", m->deps[i].name, m->deps[i].path);
    }
    fclose(fp);
    return 0;
}
