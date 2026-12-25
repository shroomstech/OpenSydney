#include "stdio.h"
#include "string.h"
#include <stdint.h>

typedef struct {
    char *buffer;
    size_t size;
    size_t length;
} out_state_t;

static void out_char(out_state_t *out, char c) {
    if (out->buffer && out->size > 0 && out->length + 1 < out->size) {
        out->buffer[out->length] = c;
    }
    out->length++;
}

static void out_repeat(out_state_t *out, char c, int count) {
    for (int i = 0; i < count; i++) {
        out_char(out, c);
    }
}

static void out_string_n(out_state_t *out, const char *s, size_t len) {
    for (size_t i = 0; i < len; i++) {
        out_char(out, s[i]);
    }
}

static int format_unsigned(char *buf, unsigned long value,
                           unsigned int base, int uppercase) {
    const char *digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    char temp[32];
    int count = 0;
    if (value == 0) {
        temp[count++] = '0';
    } else {
        while (value > 0) {
            temp[count++] = digits[value % base];
            value /= base;
        }
    }
    for (int i = 0; i < count; i++) {
        buf[i] = temp[count - 1 - i];
    }
    return count;
}

static void emit_number(out_state_t *out, const char *prefix, int prefix_len,
                        const char *digits, int digit_len, int width,
                        int precision, int left, int zero_pad) {
    int leading_zeros = 0;
    if (precision > digit_len) {
        leading_zeros = precision - digit_len;
    }
    int content_len = prefix_len + leading_zeros + digit_len;
    int padding = width > content_len ? width - content_len : 0;
    int use_zero_padding = zero_pad && !left && precision < 0;

    if (!left && !use_zero_padding) {
        out_repeat(out, ' ', padding);
    }
    out_string_n(out, prefix, (size_t)prefix_len);
    if (use_zero_padding) {
        out_repeat(out, '0', padding);
    }
    out_repeat(out, '0', leading_zeros);
    out_string_n(out, digits, (size_t)digit_len);
    if (left) {
        out_repeat(out, ' ', padding);
    }
}

static void emit_string(out_state_t *out, const char *s, size_t len,
                        int width, int left) {
    int padding = width > (int)len ? width - (int)len : 0;
    if (!left) {
        out_repeat(out, ' ', padding);
    }
    out_string_n(out, s, len);
    if (left) {
        out_repeat(out, ' ', padding);
    }
}

int vsnprintf(char *buffer, size_t size, const char *format, va_list args) {
    out_state_t out;
    out.buffer = buffer;
    out.size = size;
    out.length = 0;

    if (!format) {
        if (buffer && size > 0) {
            buffer[0] = '\0';
        }
        return 0;
    }

    const char *p = format;
    while (*p != '\0') {
        if (*p != '%') {
            out_char(&out, *p++);
            continue;
        }
        p++;
        if (*p == '%') {
            out_char(&out, '%');
            p++;
            continue;
        }

        int left = 0;
        int plus = 0;
        int space = 0;
        int zero = 0;
        int alt = 0;

        for (;;) {
            if (*p == '-') {
                left = 1;
            } else if (*p == '+') {
                plus = 1;
            } else if (*p == ' ') {
                space = 1;
            } else if (*p == '0') {
                zero = 1;
            } else if (*p == '#') {
                alt = 1;
            } else {
                break;
            }
            p++;
        }

        int width = 0;
        if (*p == '*') {
            width = va_arg(args, int);
            if (width < 0) {
                left = 1;
                width = -width;
            }
            p++;
        } else {
            while (*p >= '0' && *p <= '9') {
                width = width * 10 + (*p - '0');
                p++;
            }
        }

        int precision = -1;
        if (*p == '.') {
            p++;
            precision = 0;
            if (*p == '*') {
                precision = va_arg(args, int);
                if (precision < 0) {
                    precision = -1;
                }
                p++;
            } else {
                while (*p >= '0' && *p <= '9') {
                    precision = precision * 10 + (*p - '0');
                    p++;
                }
            }
        }

        int long_arg = 0;
        if (*p == 'l') {
            long_arg = 1;
            p++;
            if (*p == 'l') {
                p++;
            }
        } else if (*p == 'h') {
            p++;
            if (*p == 'h') {
                p++;
            }
        } else if (*p == 'z' || *p == 't' || *p == 'j') {
            long_arg = 1;
            p++;
        }

        char conv = *p;
        if (conv == '\0') {
            break;
        }
        p++;

        if (conv == 's') {
            const char *s = va_arg(args, const char *);
            if (!s) {
                s = "(null)";
            }
            size_t len = precision >= 0 ? strnlen(s, (size_t)precision) : strlen(s);
            emit_string(&out, s, len, width, left);
        } else if (conv == 'c') {
            char c = (char)va_arg(args, int);
            int padding = width > 1 ? width - 1 : 0;
            if (!left) {
                out_repeat(&out, ' ', padding);
            }
            out_char(&out, c);
            if (left) {
                out_repeat(&out, ' ', padding);
            }
        } else if (conv == 'd' || conv == 'i') {
            long value;
            if (long_arg) {
                value = va_arg(args, long);
            } else {
                value = va_arg(args, int);
            }
            int negative = value < 0;
            unsigned long magnitude = negative
                ? (0UL - (unsigned long)value)
                : (unsigned long)value;
            char prefix[2];
            int prefix_len = 0;
            if (negative) {
                prefix[prefix_len++] = '-';
            } else if (plus) {
                prefix[prefix_len++] = '+';
            } else if (space) {
                prefix[prefix_len++] = ' ';
            }
            char digits[32];
            int digit_len = format_unsigned(digits, magnitude, 10U, 0);
            if (precision == 0 && magnitude == 0) {
                digit_len = 0;
            }
            emit_number(&out, prefix, prefix_len, digits, digit_len,
                        width, precision, left, zero);
        } else if (conv == 'u' || conv == 'x' || conv == 'X' ||
                   conv == 'o' || conv == 'p') {
            unsigned long magnitude;
            if (conv == 'p') {
                magnitude = (unsigned long)(uintptr_t)va_arg(args, void *);
            } else if (long_arg) {
                magnitude = va_arg(args, unsigned long);
            } else {
                magnitude = va_arg(args, unsigned int);
            }
            unsigned int base = 10U;
            int uppercase = 0;
            if (conv == 'x' || conv == 'X' || conv == 'p') {
                base = 16U;
                uppercase = (conv == 'X');
            } else if (conv == 'o') {
                base = 8U;
            }
            char prefix[3];
            int prefix_len = 0;
            if (conv == 'p' || (alt && base == 16U && magnitude != 0)) {
                prefix[prefix_len++] = '0';
                prefix[prefix_len++] = uppercase ? 'X' : 'x';
            } else if (alt && base == 8U && magnitude != 0) {
                prefix[prefix_len++] = '0';
            }
            char digits[32];
            int digit_len = format_unsigned(digits, magnitude, base, uppercase);
            if (precision == 0 && magnitude == 0) {
                digit_len = 0;
            }
            emit_number(&out, prefix, prefix_len, digits, digit_len,
                        width, precision, left, zero);
        } else {
            out_char(&out, '%');
            out_char(&out, conv);
        }
    }

    if (buffer && size > 0) {
        size_t end = out.length < size ? out.length : size - 1;
        buffer[end] = '\0';
    }
    return (int)out.length;
}

int snprintf(char *buffer, size_t size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int result = vsnprintf(buffer, size, format, args);
    va_end(args);
    return result;
}

int vsprintf(char *buffer, const char *format, va_list args) {
    return vsnprintf(buffer, (size_t)-1, format, args);
}

int sprintf(char *buffer, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int result = vsprintf(buffer, format, args);
    va_end(args);
    return result;
}
