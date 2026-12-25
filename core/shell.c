#include "shell.h"

#define SHELL_MAX_COMMANDS 32
#define SHELL_LINE_CAPACITY 128

#define SHELL_ATTR_DEFAULT 0x07
#define SHELL_ATTR_PROMPT  0x0B
#define SHELL_ATTR_COMMAND 0x0A
#define SHELL_ATTR_HEADING 0x0F
#define SHELL_ATTR_ERROR   0x0C

#define SHELL_DEFAULT_PROMPT "sydney> "

/* Weak defaults allow the shell to link standalone; the kernel overrides these. */
__attribute__((weak)) void shell_putc(char c, unsigned char attr) {
    (void)c;
    (void)attr;
}

__attribute__((weak)) void shell_puts(const char *s, unsigned char attr) {
    (void)s;
    (void)attr;
}

__attribute__((weak)) void shell_clear_screen(unsigned char attr) {
    (void)attr;
}

__attribute__((weak)) int shell_poll_char(char *out_c) {
    (void)out_c;
    return 0;
}

static shell_cmd_t command_table[SHELL_MAX_COMMANDS];
static int command_count = 0;

static char input_buffer[SHELL_LINE_CAPACITY];
static int input_length = 0;
static int input_overflow = 0;
static int skip_lf_after_cr = 0;
static const char *shell_prompt = SHELL_DEFAULT_PROMPT;

static char ascii_lower(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + ('a' - 'A'));
    }
    return c;
}

static int ascii_equal_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (ascii_lower(*a) != ascii_lower(*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

static int is_space(char c) {
    return c == ' ' || c == '\t';
}

static const char *skip_spaces(const char *s) {
    while (is_space(*s)) {
        s++;
    }
    return s;
}

static void trim_trailing_spaces(char *s) {
    int len = 0;
    while (s[len] != '\0') {
        len++;
    }
    while (len > 0 && is_space(s[len - 1])) {
        s[--len] = '\0';
    }
}

static void reset_input(void) {
    input_length = 0;
    input_overflow = 0;
}

static void print_prompt(void) {
    shell_puts(shell_prompt, SHELL_ATTR_PROMPT);
}

void shell_list_commands(void) {
    shell_puts("Available commands:\n", SHELL_ATTR_HEADING);
    for (int i = 0; i < command_count; i++) {
        shell_puts("  ", SHELL_ATTR_DEFAULT);
        shell_puts(command_table[i].name, SHELL_ATTR_COMMAND);
        shell_puts(" - ", SHELL_ATTR_DEFAULT);
        shell_puts(command_table[i].help, SHELL_ATTR_DEFAULT);
        shell_putc('\n', SHELL_ATTR_DEFAULT);
    }
}

static void execute_line(char *line) {
    char *name = (char *)skip_spaces(line);
    if (*name == '\0') {
        return;
    }

    char *cursor = name;
    while (*cursor && !is_space(*cursor)) {
        cursor++;
    }

    const char *args = "";
    if (*cursor) {
        *cursor = '\0';
        char *arg_start = (char *)skip_spaces(cursor + 1);
        trim_trailing_spaces(arg_start);
        args = arg_start;
    }

    for (int i = 0; i < command_count; i++) {
        if (ascii_equal_ci(name, command_table[i].name)) {
            command_table[i].handler(args);
            return;
        }
    }

    shell_puts("Unknown command: ", SHELL_ATTR_ERROR);
    shell_puts(name, SHELL_ATTR_ERROR);
    shell_putc('\n', SHELL_ATTR_ERROR);
}

static void submit_input(void) {
    shell_putc('\n', SHELL_ATTR_DEFAULT);

    if (input_overflow) {
        shell_puts("Input too long\n", SHELL_ATTR_ERROR);
    } else {
        input_buffer[input_length] = '\0';
        execute_line(input_buffer);
    }

    reset_input();
    print_prompt();
}

void shell_init(const char *prompt) {
    command_count = 0;
    reset_input();
    skip_lf_after_cr = 0;
    shell_prompt = (prompt && *prompt) ? prompt : SHELL_DEFAULT_PROMPT;
}

int shell_register(const char *name, const char *help, shell_cmd_fn fn) {
    if (command_count >= SHELL_MAX_COMMANDS || !name || !*name || !fn) {
        return -1;
    }

    for (int i = 0; i < command_count; i++) {
        if (ascii_equal_ci(command_table[i].name, name)) {
            return -1;
        }
    }

    command_table[command_count].name = name;
    command_table[command_count].help = help ? help : "";
    command_table[command_count].handler = fn;
    command_count++;
    return 0;
}

void shell_handle_char(char c) {
    if (skip_lf_after_cr) {
        skip_lf_after_cr = 0;
        if (c == '\n') {
            return;
        }
    }

    if (c == '\r' || c == '\n') {
        if (c == '\r') {
            skip_lf_after_cr = 1;
        }
        submit_input();
        return;
    }

    if (c == '\b' || c == 127) {
        if (input_length > 0) {
            input_length--;
            shell_putc('\b', SHELL_ATTR_DEFAULT);
        }
        return;
    }

    if (c == '\t') {
        c = ' ';
    }

    unsigned char uc = (unsigned char)c;
    if (uc < 32 || uc > 126 || input_overflow) {
        return;
    }

    if (input_length < SHELL_LINE_CAPACITY - 1) {
        input_buffer[input_length++] = c;
        shell_putc(c, SHELL_ATTR_DEFAULT);
    } else {
        input_overflow = 1;
    }
}

void shell_run(void) {
    print_prompt();
    while (1) {
        char c = 0;
        if (shell_poll_char(&c)) {
            shell_handle_char(c);
        }
    }
}
