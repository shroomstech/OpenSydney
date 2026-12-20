#define VGA_MEMORY ((volatile unsigned char*)0xB8000)
#define VGA_COLS 80
#define VGA_ROWS 25

static int cursor_row = 0;
static int cursor_col = 0;

static void vga_putchar(char c, unsigned char attr) {
    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
        return;
    }

    int index = (cursor_row * VGA_COLS + cursor_col) * 2;
    VGA_MEMORY[index] = (unsigned char)c;
    VGA_MEMORY[index + 1] = attr;
    
    cursor_col++;
    if (cursor_col >= VGA_COLS) {
        cursor_col = 0;
        cursor_row++;
    }
}

static void vga_print(const char *str, unsigned char attr) {
    for (int i = 0; str[i] != '\0'; i++) {
        vga_putchar(str[i], attr);
    }
}

static void vga_clear(unsigned char attr) {
    for (int row = 0; row < VGA_ROWS; row++) {
        for (int col = 0; col < VGA_COLS; col ++) {
            int index = (row * VGA_COLS + col) * 2;
            VGA_MEMORY[index] = ' ';
            VGA_MEMORY[index + 1] = attr;
        }
    }
    cursor_row = 0;
    cursor_col = 0;
}

void kernel_main(void) {
    /*volatile unsigned char *vga = (volatile unsigned char *)0xB8000;
    vga[2] = 'K';
    vga[3] = 0x0E;*/
    vga_clear(0x07);
    vga_print("G'day from OpenSydney v0.1!\n", 0x0f);
    vga_print("Monolithic 32-Bit mode is active mate\n", 0x0A);
}