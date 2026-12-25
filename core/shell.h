#ifndef OPENSYDNEY_SHELL_H
#define OPENSYDNEY_SHELL_H

typedef void (*shell_cmd_fn)(const char *args);

typedef struct {
    const char *name;
    const char *help;
    shell_cmd_fn handler;
} shell_cmd_t;

/* Platform I/O hooks provided by the kernel. */
void shell_putc(char c, unsigned char attr);
void shell_puts(const char *s, unsigned char attr);
void shell_clear_screen(unsigned char attr);
int shell_poll_char(char *out_c);

void shell_init(const char *prompt);
int shell_register(const char *name, const char *help, shell_cmd_fn fn);
void shell_list_commands(void);
void shell_handle_char(char c);
void shell_run(void);

#endif
