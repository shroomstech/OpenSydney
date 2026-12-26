#include "panic.h"
#include "shell.h"

#define PANIC_ATTR 0x0F /* Black background, bright white text */

static void print_u32(uint32_t val) {
    char buf[11];
    int i = 0;

    if (val == 0) {
        shell_putc('0', PANIC_ATTR);
        return;
    }

    while (val > 0 && i < 10) {
        buf[i++] = (char)('0' + (val % 10));
        val /= 10;
    }
    while (i > 0) {
        shell_putc(buf[--i], PANIC_ATTR);
    }
}

__attribute__((noreturn))
void kernel_panic(const char *reason, const char *file, uint32_t line) {
    __asm__ volatile ("cli");

    shell_clear_screen(PANIC_ATTR);
    shell_puts("=== OPENSYDNEY KERNEL PANIC ===\n\n", PANIC_ATTR);

    shell_puts("Reason : ", PANIC_ATTR);
    shell_puts(reason ? reason : "Unknown panic", PANIC_ATTR);
    shell_putc('\n', PANIC_ATTR);

    if (file) {
        shell_puts("Source : ", PANIC_ATTR);
        shell_puts(file, PANIC_ATTR);
        shell_putc(':', PANIC_ATTR);
        print_u32(line);
        shell_putc('\n', PANIC_ATTR);
    }

    shell_puts("\nSystem halted. The Processor has stopped processing\nplease reboot Device to prevent more damages.\n", PANIC_ATTR);

    for (;;) {
        __asm__ volatile ("hlt");
    }
}
