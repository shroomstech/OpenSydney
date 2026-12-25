#include "commands.h"

void cmd_clear(const char *args) {
    (void)args;
    shell_clear_screen(0x07);
}
