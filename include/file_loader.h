#ifndef ZEVQIR_FILE_LOADER_H
#define ZEVQIR_FILE_LOADER_H

#include <stddef.h>
#include "diag.h"

#define ZEVQIR_MAX_FILE_BYTES (16U * 1024U * 1024U)

typedef struct {
    char *data;
    size_t length;
    char *path;
} SourceBuffer;

int file_has_zvk_ext(const char *path);
int file_load(const char *path, SourceBuffer *out, Diagnostic *err);
int file_load_raw(const char *path, SourceBuffer *out, Diagnostic *err);
void file_free(SourceBuffer *buf);

#endif /* ZEVQIR_FILE_LOADER_H */
