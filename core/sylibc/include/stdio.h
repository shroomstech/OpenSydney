#ifndef SYLIBC_STDIO_H
#define SYLIBC_STDIO_H

#include <stddef.h>
#include <stdarg.h>

int vsnprintf(char *buffer, size_t size, const char *format, va_list args);
int snprintf(char *buffer, size_t size, const char *format, ...);
int vsprintf(char *buffer, const char *format, va_list args);
int sprintf(char *buffer, const char *format, ...);

#endif
