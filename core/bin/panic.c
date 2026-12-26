#include "panic.h"

void cmd_panic(const char *args) {
    if (args && *args != '\0') {
        kernel_panic(args, "cmd_panic", 0);
    }
    PANIC("User Triggered kernel panic");
}
