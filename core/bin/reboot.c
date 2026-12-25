#include "commands.h"
#include <stdint.h>

static inline void reboot_outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

void cmd_reboot(const char *args) {
    (void)args;
    shell_puts("Rebooting OpenSydney...\n", 0x0C);
    reboot_outb(0x64, 0xFE);
    for (;;) {
        __asm__ volatile ("cli");
        __asm__ volatile ("hlt");
    }
}
