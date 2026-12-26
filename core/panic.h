/* the Kernel Panic Header file */
#ifndef OPENSYDNEY_PANIC_H
#define OPENSYDNEY_PANIC_H

#include <stdint.h>

__attribute__((noreturn))
void kernel_panic(const char *reason, const char *file, uint32_t line);

#define PANIC(msg) kernel_panic((msg), __FILE__, (uint32_t)__LINE__)

#endif
