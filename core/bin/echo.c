#include "commands.h"

void cmd_echo(const char *args) {
    if (args && *args) {
        shell_puts(args, 0x07);
    }
    shell_putc('\n', 0x07);
}
