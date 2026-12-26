#include "file_loader.h"
#include "version.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup_cstr(const char *s) {
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, s, len + 1);
    return copy;
}

int file_has_zvk_ext(const char *path) {
    if (path == NULL) {
        return 0;
    }
    size_t plen = strlen(path);
    size_t elen = strlen(ZEVQIR_EXT);
    if (plen < elen) {
        return 0;
    }
    return strcmp(path + (plen - elen), ZEVQIR_EXT) == 0;
}

int file_load_raw(const char *path, SourceBuffer *out, Diagnostic *err) {
    if (out == NULL) {
        return -1;
    }
    memset(out, 0, sizeof(*out));
    if (path == NULL || path[0] == '\0') {
        diag_set(err, DIAG_IO, "<input>", 0, 0, "empty file path");
        return -1;
    }

    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        diag_set(err, DIAG_IO, path, 0, 0, "cannot open file: %s", strerror(errno));
        return -1;
    }

    size_t cap = 4096;
    size_t len = 0;
    char *buf = malloc(cap);
    if (buf == NULL) {
        fclose(fp);
        diag_set(err, DIAG_IO, path, 0, 0, "out of memory reading file");
        return -1;
    }

    for (;;) {
        size_t avail = cap - len - 1;
        if (avail == 0) {
            if (cap >= ZEVQIR_MAX_FILE_BYTES + 1) {
                free(buf);
                fclose(fp);
                diag_set(err, DIAG_IO, path, 0, 0, "file exceeds 16 MiB limit");
                return -1;
            }
            size_t new_cap = cap * 2;
            if (new_cap > ZEVQIR_MAX_FILE_BYTES + 1) {
                new_cap = ZEVQIR_MAX_FILE_BYTES + 1;
            }
            char *tmp = realloc(buf, new_cap);
            if (tmp == NULL) {
                free(buf);
                fclose(fp);
                diag_set(err, DIAG_IO, path, 0, 0, "out of memory reading file");
                return -1;
            }
            buf = tmp;
            cap = new_cap;
            avail = cap - len - 1;
        }
        size_t nread = fread(buf + len, 1, avail, fp);
        len += nread;
        if (nread < avail) {
            if (ferror(fp)) {
                free(buf);
                fclose(fp);
                diag_set(err, DIAG_IO, path, 0, 0, "read error: %s", strerror(errno));
                return -1;
            }
            break;
        }
    }

    fclose(fp);
    buf[len] = '\0';

    char *path_copy = dup_cstr(path);
    if (path_copy == NULL) {
        free(buf);
        diag_set(err, DIAG_IO, path, 0, 0, "out of memory copying path");
        return -1;
    }

    out->data = buf;
    out->length = len;
    out->path = path_copy;
    return 0;
}

int file_load(const char *path, SourceBuffer *out, Diagnostic *err) {
    if (!file_has_zvk_ext(path)) {
        diag_set(err, DIAG_IO, path, 0, 0, "expected file extension '%s'", ZEVQIR_EXT);
        return -1;
    }
    return file_load_raw(path, out, err);
}

void file_free(SourceBuffer *buf) {
    if (buf == NULL) {
        return;
    }
    free(buf->data);
    free(buf->path);
    buf->data = NULL;
    buf->path = NULL;
    buf->length = 0;
}
