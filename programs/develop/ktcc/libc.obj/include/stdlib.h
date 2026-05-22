#ifndef _STDLIB_H_
#define _STDLIB_H_

#include <stddef.h>

#define RAND_MAX 65535
#ifndef NULL
#define NULL ((void*)0)
#endif

#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))

typedef struct {
    int quot;
    int rem;
} div_t;

typedef struct {
    long quot;
    long rem;
} ldiv_t;

typedef struct {
    long long quot;
    long long rem;
} lldiv_t;

static inline div_t div(int num, int den)
{
    return (div_t) { num / den, num % den };
}

static inline ldiv_t ldiv(long num, long den)
{
    return (ldiv_t) { num / den, num % den };
}

static inline lldiv_t lldiv(long long num, long long den)
{
    return (lldiv_t) { num / den, num % den };
}

void* LIBC_DLLAPI(malloc, size_t size);
void* LIBC_DLLAPI(calloc, size_t num, size_t size);
void* LIBC_DLLAPI(realloc, void* ptr, size_t newsize);
void LIBC_DLLAPI(free, void* ptr);

long int LIBC_DLLAPI(strtol, const char* str, char** endptr, int base);

int LIBC_DLLAPI(atexit, void (*func)(void));

void LIBC_DLLAPI(exit, int status);

void LIBC_DLLAPI(_exit,int status);
#ifndef _Exit
#define _Exit(status) _exit(status)
#endif

void LIBC_DLLAPI(abort, void);

void LIBC_DLLAPI(srand, unsigned s);
int LIBC_DLLAPI(rand, void);

void LIBC_DLLAPI(__assert_fail, const char* expr, const char* file, int line, const char* func);
void LIBC_DLLAPI(qsort, void* base0, size_t n, size_t size, int (*compar)(const void*, const void*));

double LIBC_DLLAPI(strtod, const char* s, char** sret);
double LIBC_DLLAPI(atof, const char* ascii);

int LIBC_DLLAPI(atoi, const char* s);
long LIBC_DLLAPI(atol, const char*);
long long LIBC_DLLAPI(atoll, const char*);
void LIBC_DLLAPI(itoa, int n, char* s);

int LIBC_DLLAPI(abs, int);
long LIBC_DLLAPI(labs, long);
long long LIBC_DLLAPI(llabs, long long);

#endif
