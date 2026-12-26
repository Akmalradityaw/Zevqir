#ifndef ZEVQIR_PKG_H
#define ZEVQIR_PKG_H

#include <stddef.h>
#include "diag.h"

typedef struct {
    char name[64];
    char path[256];
    char entry[128];
} PkgDep;

typedef struct {
    char name[64];
    char version[32];
    char entry[128];
    PkgDep *deps;
    size_t dep_count;
} PkgManifest;

int pkg_name_is_valid(const char *name);
int pkg_manifest_load(const char *file, PkgManifest *out, Diagnostic *err);
void pkg_manifest_free(PkgManifest *m);
int pkg_manifest_save(const char *file, const PkgManifest *m, Diagnostic *err);

int pkg_cmd_init(const char *dir, Diagnostic *err);
int pkg_cmd_add(const char *name, const char *dep_path, Diagnostic *err);
int pkg_cmd_list(Diagnostic *err);
int pkg_cmd_install(Diagnostic *err);
int pkg_resolve_import(const char *base_file, const char *pkg_name, char *out_path, size_t out_size, Diagnostic *err);

#endif /* ZEVQIR_PKG_H */
