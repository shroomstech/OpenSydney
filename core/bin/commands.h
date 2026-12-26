#ifndef OPENSYDNEY_COMMANDS_H
#define OPENSYDNEY_COMMANDS_H

#include "shell.h"

void cmd_help(const char *args);
void cmd_clear(const char *args);
void cmd_echo(const char *args);
void cmd_uptime(const char *args);
void cmd_pwdc(const char *args);
void cmd_about(const char *args);
void cmd_banner(const char *args);
void cmd_panic(const char *args);
void cmd_calc(const char *args);
void cmd_meminfo(const char *args);
void cmd_random(const char *args);
void cmd_reboot(const char *args);
void cmd_palette(const char *args);

void shell_register_commands(void);

#endif
