#include "commands.h"

void cmd_help(const char *args) {
    (void)args;
    shell_list_commands();
}
