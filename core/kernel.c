#include <stdint.h>
#include "shell.h"
#include "commands.h"
#include "isr.h"

#define VGA_MEMORY ((volatile unsigned char*)0xB8000)
#define VGA_COLS 80
#define VGA_ROWS 25

#define PS2_DATA_PORT   0x60
#define PS2_STATUS_PORT 0x64

static int cursor_row = 0;
static int cursor_col = 0;
static int shift_pressed = 0;

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static void vga_sync_cursor(void) {
    uint16_t pos = (uint16_t)(cursor_row * VGA_COLS + cursor_col);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

static void vga_scroll_if_needed(unsigned char attr) {
    if (cursor_row < VGA_ROWS) {
        return;
    }

    for (int row = 1; row < VGA_ROWS; row++) {
        for (int col = 0; col < VGA_COLS; col++) {
            int dst = ((row - 1) * VGA_COLS + col) * 2;
            int src = (row * VGA_COLS + col) * 2;
            VGA_MEMORY[dst] = VGA_MEMORY[src];
            VGA_MEMORY[dst + 1] = VGA_MEMORY[src + 1];
        }
    }

    int last_row = VGA_ROWS - 1;
    for (int col = 0; col < VGA_COLS; col++) {
        int idx = (last_row * VGA_COLS + col) * 2;
        VGA_MEMORY[idx] = ' ';
        VGA_MEMORY[idx + 1] = attr;
    }
    cursor_row = VGA_ROWS - 1;
}

static void vga_putchar(char c, unsigned char attr) {
    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
        vga_scroll_if_needed(attr);
        vga_sync_cursor();
        return;
    }

    if (c == '\b') {
        if (cursor_col > 0) {
            cursor_col--;
        } else if (cursor_row > 0) {
            cursor_row--;
            cursor_col = VGA_COLS - 1;
        }
        int idx = (cursor_row * VGA_COLS + cursor_col) * 2;
        VGA_MEMORY[idx] = ' ';
        VGA_MEMORY[idx + 1] = attr;
        vga_sync_cursor();
        return;
    }

    vga_scroll_if_needed(attr);
    int index = (cursor_row * VGA_COLS + cursor_col) * 2;
    VGA_MEMORY[index] = (unsigned char)c;
    VGA_MEMORY[index + 1] = attr;

    cursor_col++;
    if (cursor_col >= VGA_COLS) {
        cursor_col = 0;
        cursor_row++;
        vga_scroll_if_needed(attr);
    }
    vga_sync_cursor();
}

static void vga_print(const char *str, unsigned char attr) {
    if (!str) {
        return;
    }
    for (int i = 0; str[i] != '\0'; i++) {
        vga_putchar(str[i], attr);
    }
}

static void vga_clear(unsigned char attr) {
    for (int row = 0; row < VGA_ROWS; row++) {
        for (int col = 0; col < VGA_COLS; col++) {
            int index = (row * VGA_COLS + col) * 2;
            VGA_MEMORY[index] = ' ';
            VGA_MEMORY[index + 1] = attr;
        }
    }
    cursor_row = 0;
    cursor_col = 0;
    vga_sync_cursor();
}

static char scancode_to_ascii(uint8_t sc, int shifted) {
    static const char normal[128] = {
        0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
        '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
        0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
        0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
        '*', 0, ' '
    };
    static const char shift_map[128] = {
        0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
        '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
        0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
        0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
        '*', 0, ' '
    };

    if (sc >= 128) {
        return 0;
    }
    return shifted ? shift_map[sc] : normal[sc];
}

static int ps2_poll_char(char *out_c) {
    uint8_t status = inb(PS2_STATUS_PORT);
    if ((status & 0x01) == 0) {
        return 0;
    }
    /* Bit 5 (0x20) marks aux/mouse data on some controllers */
    if (status & 0x20) {
        (void)inb(PS2_DATA_PORT);
        return 0;
    }

    uint8_t sc = inb(PS2_DATA_PORT);
    if (sc == 0xE0) {
        return 0;
    }

    if (sc == 0x2A || sc == 0x36) {
        shift_pressed = 1;
        return 0;
    }
    if (sc == 0xAA || sc == 0xB6) {
        shift_pressed = 0;
        return 0;
    }

    /* Ignore key release (break codes) */
    if (sc & 0x80) {
        return 0;
    }

    char c = scancode_to_ascii(sc, shift_pressed);
    if (c != 0) {
        *out_c = c;
        return 1;
    }
    return 0;
}

void shell_putc(char c, unsigned char attr) {
    vga_putchar(c, attr);
}

void shell_puts(const char *s, unsigned char attr) {
    vga_print(s, attr);
}

void shell_clear_screen(unsigned char attr) {
    vga_clear(attr);
}

int shell_poll_char(char *out_c) {
    if (ps2_poll_char(out_c)) {
        return 1;
    }
    return 0;
}

void kernel_main(void) {
    vga_clear(0x07);
    interrupts_init();
    /*shell_puts("G'day from OpenSydney v0.1!\n", 0x0F);
    shell_puts("64-bit long mode is active mate\n", 0x0A);*/

    cmd_banner("welcome\n");
    shell_init("sydney> ");
    shell_register_commands();
    shell_run();
}
