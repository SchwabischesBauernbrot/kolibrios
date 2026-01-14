#include <stdlib.h>
#include <sys/ksys.h>

void* calloc(size_t num, size_t size)
{
    void* ptr = malloc(num * size); // malloc сам в __errno насрет, если надо будет
    memset(ptr, 0, num * size);
    return ptr;
}
