#include <stdio.h>
#include "version.h"

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    printf("%s v%s (bootstrap ready)\n", ZEVQIR_NAME, ZEVQIR_VERSION);
    return 0;
}
