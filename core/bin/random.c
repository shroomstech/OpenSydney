#include "commands.h"
#include "stdio.h"
#include "stdlib.h"

void cmd_random(const char *args) {
    static int seeded = 0;
    if (!seeded) {
        srand(0x5359444EU);
        seeded = 1;
    }

    long count = 1;
    if (args && *args != '\0') {
        char *end = NULL;
        count = strtol(args, &end, 10);
        if (end == args || *end != '\0' || count < 1) {
            shell_puts("usage: random [count 1..32]\n", 0x0C);
            return;
        }
        if (count > 32) {
            count = 32;
        }
    }

    for (long i = 0; i < count; i++) {
        char output[16];
        const char *format = (i + 1 == count) ? "%d\n" : "%d ";
        (void)snprintf(output, sizeof(output), format, rand());
        shell_puts(output, 0x07);
    }
}
