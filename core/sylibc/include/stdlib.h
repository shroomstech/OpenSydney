#ifndef SYLIBC_STDLIB_H
#define SYLIBC_STDLIB_H

#include <stddef.h>

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX     32767

typedef struct {
    int quot;
    int rem;
} div_t;

typedef struct {
    long int quot;
    long int rem;
} ldiv_t;

int abs(int value);
long int labs(long int value);
div_t div(int numer, int denom);
ldiv_t ldiv(long int numer, long int denom);

int atoi(const char *str);
long int atol(const char *str);
long int strtol(const char *str, char **endptr, int base);
unsigned long int strtoul(const char *str, char **endptr, int base);

void *malloc(size_t size);
void *calloc(size_t count, size_t size);
void *realloc(void *ptr, size_t size);
void free(void *ptr);

void srand(unsigned int seed);
int rand(void);

void qsort(void *base, size_t count, size_t size,
           int (*compare)(const void *, const void *));
void *bsearch(const void *key, const void *base, size_t count, size_t size,
              int (*compare)(const void *, const void *));

void abort(void) __attribute__((noreturn));
void exit(int status) __attribute__((noreturn));

/* OpenSydney allocator diagnostics. */
size_t sylibc_heap_total(void);
size_t sylibc_heap_used(void);

#endif
