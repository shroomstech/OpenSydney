#include "commands.h"

void cmd_uptime(const char *args) {
    (void)args;
    shell_puts("uptime: 0 ticks\n", 0x07);
}
