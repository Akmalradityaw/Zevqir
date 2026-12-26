#ifndef ZEVQIR_JSON_H
#define ZEVQIR_JSON_H

#include <stddef.h>
#include "diag.h"
#include "value.h"

#define ZEVQIR_MAX_JSON_DEPTH 64

int json_parse(const char *src, size_t len, ZValue *out, Diagnostic *err);
int json_stringify(const ZValue *val, char **out_str, size_t *out_len, Diagnostic *err);
int json_escape_str(const char *src, size_t len, char **out_str, size_t *out_len);

#endif /* ZEVQIR_JSON_H */
