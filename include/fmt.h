#ifndef ZEVQIR_FMT_H
#define ZEVQIR_FMT_H

#include <stdio.h>
#include "diag.h"

int fmt_source(const char *src, const char *file, FILE *out, Diagnostic *err);
int test_runner_exec(const char *src, const char *file, FILE *out, Diagnostic *err);

#endif /* ZEVQIR_FMT_H */
