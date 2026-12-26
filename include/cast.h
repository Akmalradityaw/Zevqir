#ifndef ZEVQIR_CAST_H
#define ZEVQIR_CAST_H

#include "diag.h"
#include "value.h"

int value_cast(const ZValue *src, ZTypeKind target, ZValue *out,
               Diagnostic *err, const char *file, int line, int col);

#endif /* ZEVQIR_CAST_H */
