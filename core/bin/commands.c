#include "commands.h"

void shell_register_commands(void) {
    (void)shell_register("help", "List available commands", cmd_help);
    (void)shell_register("clear", "Clear the VGA screen", cmd_clear);
    (void)shell_register("echo", "Print text back to the screen", cmd_echo);
    (void)shell_register("katifetch", "Show OpenSydney system summary", cmd_katifetch);
    (void)shell_register("uptime", "Show timer ticks / uptime", cmd_uptime);
    (void)shell_register("pwdc", "Show current path / directory list", cmd_pwdc);
    (void)shell_register("about", "Show OpenSydney version info", cmd_about);
    (void)shell_register("banner", "Print the OpenSydney banner", cmd_banner);
    (void)shell_register("calc", "Evaluate an integer expression", cmd_calc);
    (void)shell_register("meminfo", "Show libc heap usage", cmd_meminfo);
    (void)shell_register("random", "Print pseudo-random numbers", cmd_random);
    (void)shell_register("reboot", "Reboot the machine", cmd_reboot);
    (void)shell_register("palette", "Show the VGA text palette", cmd_palette);
}
