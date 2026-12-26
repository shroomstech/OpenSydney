#include "commands.h"

void cmd_about(const char *args) {
    (void)args;
    shell_puts("OpenSydney v1.0 - a non-Unix 64-bit kernel\n", 0x0F);
    shell_puts("Southern Hemisphere systems, mate.\n", 0x0A);
}
