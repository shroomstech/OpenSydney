#include "commands.h"

void cmd_banner(const char *args) {
    (void)args;
    shell_puts("=============================================\n", 0x0B);
    shell_puts("  O P E N   S Y D N E Y   ::   DOWN UNDER OS\n", 0x0F);
    shell_puts("=============================================\n", 0x0B);
    shell_puts("  G'day! Type 'help' to see what we can do.\n", 0x0A);
}
