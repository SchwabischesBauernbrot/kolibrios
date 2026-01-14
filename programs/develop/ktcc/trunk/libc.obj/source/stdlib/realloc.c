#include <stdlib.h>
#include <string.h>
#include <sys/ksys.h>
#include "_mem.h"

void* realloc(void* ptr, size_t newsize)
{
    if (ptr == NULL)
        return NULL;

    struct mem_node* node = GET_MEM_NODE_HEADER(ptr);
    void* new_ptr;

    if (node->size >= newsize) { // если новый размер влезает в ноду
        node->free = node->size - newsize;
        new_ptr = ptr;
    } else { // если не влезает, то трушно выделятся память
        new_ptr = malloc(newsize);

        if (ptr != NULL && new_ptr != NULL) {
            memcpy(new_ptr, ptr, min(newsize, node->size));
            free(ptr);
        }
    }

    return new_ptr;
}
