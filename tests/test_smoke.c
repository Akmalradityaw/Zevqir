#include <stdio.h>
#include <string.h>
#include "version.h"

static int check_non_empty(const char *label, const char *value) {
    if (value == NULL || strlen(value) == 0) {
        fprintf(stderr, "[ERR] test_smoke: %s must not be empty\n", label);
        return 1;
    }
    return 0;
}

int main(void) {
    int failures = 0;

    failures += check_non_empty("ZEVQIR_NAME", ZEVQIR_NAME);
    failures += check_non_empty("ZEVQIR_VERSION", ZEVQIR_VERSION);
    failures += check_non_empty("ZEVQIR_EXT", ZEVQIR_EXT);

    if (strcmp(ZEVQIR_EXT, ".zvk") != 0) {
        fprintf(stderr, "[ERR] test_smoke: expected ZEVQIR_EXT to be '.zvk', got '%s'\n", ZEVQIR_EXT);
        failures += 1;
    }

    if (failures > 0) {
        fprintf(stderr, "[ERR] test_smoke: %d check(s) failed\n", failures);
        return 1;
    }

    printf("[OK] test_smoke: %s v%s (%s) passed\n", ZEVQIR_NAME, ZEVQIR_VERSION, ZEVQIR_EXT);
    return 0;
}
