#include "commands.h"

void cmd_pwdc(const char *args) {
    (void)args;
    shell_puts("/\n", 0x07);
}
