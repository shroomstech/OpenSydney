#include "commands.h"

void cmd_palette(const char *args) {
    (void)args;
    shell_puts("VGA text palette:\n", 0x0F);
    for (int color = 0; color < 16; color++) {
        unsigned char attr = (unsigned char)color;
        if (color == 0) {
            attr = 0x70; /* black on light grey so it stays visible */
        }
        char label = (char)(color < 10 ? ('0' + color) : ('A' + color - 10));
        shell_putc(label, attr);
        shell_putc(label, attr);
        shell_putc(' ', 0x07);
    }
    shell_putc('\n', 0x07);
}
