#include "stdlib.h"
#include "string.h"
#include "ctype.h"
#include "errno.h"
#include "limits.h"
#include "assert.h"

#define HEAP_SIZE (64U * 1024U)
#define BLOCK_ALIGN 8U

typedef struct heap_block {
    size_t size;
    unsigned int used;
    struct heap_block *next;
    unsigned int reserved;
} heap_block_t;

static unsigned char heap_area[HEAP_SIZE] __attribute__((aligned(8)));
static heap_block_t *heap_head = NULL;

static void heap_ensure_init(void) {
    if (heap_head) {
        return;
    }
    heap_head = (heap_block_t *)(void *)heap_area;
    heap_head->size = HEAP_SIZE - sizeof(heap_block_t);
    heap_head->used = 0;
    heap_head->next = NULL;
    heap_head->reserved = 0;
}

static size_t align_size(size_t size) {
    size_t mask = BLOCK_ALIGN - 1U;
    if (size > (size_t)-1 - mask) {
        return 0;
    }
    return (size + mask) & ~mask;
}

void *malloc(size_t size) {
    if (size == 0) {
        return NULL;
    }
    size = align_size(size);
    if (size == 0) {
        return NULL;
    }

    heap_ensure_init();
    heap_block_t *block = heap_head;
    while (block) {
        if (!block->used && block->size >= size) {
            if (block->size >= size + sizeof(heap_block_t) + BLOCK_ALIGN) {
                heap_block_t *rest = (heap_block_t *)(void *)(
                    (unsigned char *)(block + 1) + size);
                rest->size = block->size - size - sizeof(heap_block_t);
                rest->used = 0;
                rest->next = block->next;
                rest->reserved = 0;
                block->next = rest;
                block->size = size;
            }
            block->used = 1;
            return (void *)(block + 1);
        }
        block = block->next;
    }
    return NULL;
}

void free(void *ptr) {
    if (!ptr) {
        return;
    }
    heap_block_t *block = ((heap_block_t *)ptr) - 1;
    block->used = 0;

    heap_block_t *cursor = heap_head;
    while (cursor && cursor->next) {
        if (!cursor->used && !cursor->next->used) {
            cursor->size += sizeof(heap_block_t) + cursor->next->size;
            cursor->next = cursor->next->next;
        } else {
            cursor = cursor->next;
        }
    }
}

void *calloc(size_t count, size_t size) {
    if (count != 0 && size > (size_t)-1 / count) {
        return NULL;
    }
    size_t total = count * size;
    if (total == 0) {
        return NULL;
    }
    void *ptr = malloc(total);
    if (ptr) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void *realloc(void *ptr, size_t size) {
    if (!ptr) {
        return malloc(size);
    }
    if (size == 0) {
        free(ptr);
        return NULL;
    }

    size_t aligned = align_size(size);
    if (aligned == 0) {
        return NULL;
    }

    heap_block_t *block = ((heap_block_t *)ptr) - 1;
    if (block->size >= aligned) {
        return ptr;
    }

    void *replacement = malloc(size);
    if (!replacement) {
        return NULL;
    }
    memcpy(replacement, ptr, block->size);
    free(ptr);
    return replacement;
}

size_t sylibc_heap_total(void) {
    return HEAP_SIZE;
}

size_t sylibc_heap_used(void) {
    heap_ensure_init();
    size_t used = 0;
    heap_block_t *block = heap_head;
    while (block) {
        if (block->used) {
            used += block->size + sizeof(heap_block_t);
        }
        block = block->next;
    }
    return used;
}

int abs(int value) {
    return value < 0 ? -value : value;
}

long int labs(long int value) {
    return value < 0 ? -value : value;
}

div_t div(int numer, int denom) {
    div_t result;
    result.quot = 0;
    result.rem = 0;
    if (denom == 0) {
        return result;
    }
    result.quot = numer / denom;
    result.rem = numer % denom;
    return result;
}

ldiv_t ldiv(long int numer, long int denom) {
    ldiv_t result;
    result.quot = 0;
    result.rem = 0;
    if (denom == 0) {
        return result;
    }
    result.quot = numer / denom;
    result.rem = numer % denom;
    return result;
}

static int digit_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 10;
    }
    return -1;
}

static unsigned long parse_magnitude(const char *str, char **endptr, int base,
                                      int *negative, int *overflow, int *any) {
    const char *s = str;
    *negative = 0;
    *overflow = 0;
    *any = 0;

    while (isspace((unsigned char)*s)) {
        s++;
    }
    if (*s == '+' || *s == '-') {
        *negative = (*s == '-');
        s++;
    }

    if (base == 0) {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
            base = 16;
            s += 2;
        } else if (s[0] == '0') {
            base = 8;
        } else {
            base = 10;
        }
    } else if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }

    if (base < 2 || base > 36) {
        errno = EINVAL;
        if (endptr) {
            *endptr = (char *)str;
        }
        return 0;
    }

    unsigned long value = 0;
    unsigned long ul_base = (unsigned long)base;
    unsigned long cutoff = ULONG_MAX / ul_base;
    unsigned long cutlim = ULONG_MAX % ul_base;

    while (*s != '\0') {
        int digit = digit_value(*s);
        if (digit < 0 || digit >= base) {
            break;
        }
        *any = 1;
        if (value > cutoff || (value == cutoff && (unsigned long)digit > cutlim)) {
            *overflow = 1;
        } else {
            value = value * ul_base + (unsigned long)digit;
        }
        s++;
    }

    if (!*any) {
        if (endptr) {
            *endptr = (char *)str;
        }
        return 0;
    }
    if (endptr) {
        *endptr = (char *)s;
    }
    return value;
}

long int strtol(const char *str, char **endptr, int base) {
    int negative = 0;
    int overflow = 0;
    int any = 0;
    unsigned long magnitude = parse_magnitude(str, endptr, base,
                                               &negative, &overflow, &any);
    if (!any) {
        return 0;
    }

    if (negative) {
        if (overflow || magnitude > (unsigned long)LONG_MAX + 1UL) {
            errno = ERANGE;
            return LONG_MIN;
        }
        return (long int)(0UL - magnitude);
    }
    if (overflow || magnitude > (unsigned long)LONG_MAX) {
        errno = ERANGE;
        return LONG_MAX;
    }
    return (long int)magnitude;
}

unsigned long int strtoul(const char *str, char **endptr, int base) {
    int negative = 0;
    int overflow = 0;
    int any = 0;
    unsigned long magnitude = parse_magnitude(str, endptr, base,
                                               &negative, &overflow, &any);
    if (!any) {
        return 0;
    }
    if (overflow) {
        errno = ERANGE;
        return ULONG_MAX;
    }
    if (negative) {
        return 0UL - magnitude;
    }
    return magnitude;
}

int atoi(const char *str) {
    return (int)strtol(str, NULL, 10);
}

long int atol(const char *str) {
    return strtol(str, NULL, 10);
}

static unsigned long rand_state = 1UL;

void srand(unsigned int seed) {
    rand_state = seed ? (unsigned long)seed : 1UL;
}

int rand(void) {
    rand_state = rand_state * 1103515245UL + 12345UL;
    return (int)((rand_state >> 16) & 0x7FFFUL);
}

static void swap_bytes(unsigned char *a, unsigned char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        unsigned char t = a[i];
        a[i] = b[i];
        b[i] = t;
    }
}

void qsort(void *base, size_t count, size_t size,
           int (*compare)(const void *, const void *)) {
    if (!base || !compare || count < 2 || size == 0) {
        return;
    }
    unsigned char *bytes = (unsigned char *)base;
    for (size_t i = 1; i < count; i++) {
        size_t j = i;
        while (j > 0 &&
               compare(bytes + (j - 1) * size, bytes + j * size) > 0) {
            swap_bytes(bytes + (j - 1) * size, bytes + j * size, size);
            j--;
        }
    }
}

void *bsearch(const void *key, const void *base, size_t count, size_t size,
              int (*compare)(const void *, const void *)) {
    if (!key || !base || !compare || size == 0) {
        return NULL;
    }
    const unsigned char *bytes = (const unsigned char *)base;
    size_t low = 0;
    size_t high = count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        const unsigned char *elem = bytes + mid * size;
        int cmp = compare(key, elem);
        if (cmp == 0) {
            return (void *)elem;
        }
        if (cmp < 0) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }
    return NULL;
}

void abort(void) {
    for (;;) {
        __asm__ volatile ("cli");
        __asm__ volatile ("hlt");
    }
}

void exit(int status) {
    (void)status;
    abort();
}

void __sylibc_assert_fail(const char *expr, const char *file, int line) {
    (void)expr;
    (void)file;
    (void)line;
    abort();
}
