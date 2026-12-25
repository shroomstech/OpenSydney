#include "commands.h"
#include "stdio.h"
#include "stdlib.h"

void cmd_meminfo(const char *args) {
    (void)args;
    size_t used = sylibc_heap_used();
    size_t total = sylibc_heap_total();
    unsigned int percent = total != 0
        ? (unsigned int)((used * 100U) / total)
        : 0U;

    char line[96];
    (void)snprintf(line, sizeof(line),
                   "Heap: %u / %u bytes used (%u%%)\n",
                   (unsigned int)used, (unsigned int)total, percent);
    shell_puts(line, 0x07);
    shell_puts("Allocator: first-fit free list, 64 KiB arena\n", 0x0A);
}
