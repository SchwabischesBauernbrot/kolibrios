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

void* DLLAPI(malloc, size_t size);
void* DLLAPI(calloc, size_t num, size_t size);
void* DLLAPI(realloc, void* ptr, size_t newsize);
void DLLAPI(free, void* ptr);

long int DLLAPI(strtol, const char* str, char** endptr, int base);

int DLLAPI(atexit, void (*func)(void));

void DLLAPI(exit, int status);

void DLLAPI(_exit,int status);
#ifndef _Exit
#define _Exit(status) _exit(status)
#endif

void DLLAPI(abort, void);

void DLLAPI(srand, unsigned s);
int DLLAPI(rand, void);

void DLLAPI(__assert_fail, const char* expr, const char* file, int line, const char* func);
void DLLAPI(qsort, void* base0, size_t n, size_t size, int (*compar)(const void*, const void*));

double DLLAPI(strtod, const char* s, char** sret);
double DLLAPI(atof, const char* ascii);

int DLLAPI(atoi, const char* s);
long DLLAPI(atol, const char*);
long long DLLAPI(atoll, const char*);
void DLLAPI(itoa, int n, char* s);

int DLLAPI(abs, int);
long DLLAPI(labs, long);
long long DLLAPI(llabs, long long);

#endif
