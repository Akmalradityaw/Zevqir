#ifndef ZEVQIR_DOTENV_H
#define ZEVQIR_DOTENV_H

#include "diag.h"

int dotenv_load(const char *path, Diagnostic *err);
const char *dotenv_get(const char *key, const char *fallback);
void dotenv_clear(void);

#endif /* ZEVQIR_DOTENV_H */
