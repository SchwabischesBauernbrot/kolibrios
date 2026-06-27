#include <stdlib.h>
#include <stdio.h>
#include "../source/stdlib/_mem.h"

void draw_node(const struct mem_node* node)
{
    printf("node:\t%p\nsize:\t%d\nfree:\t%p\nnext:\t%p\nlast:\t%p\n", node, node->size, node->free, node->next, node->last);
}

void draw_map()
{
    const struct mem_node* node = __mem_node;

    while (node) {
        draw_node(node);
        node = node->next;
    }
}

void single_malloc()
{
    puts(__FUNCTION__);
    void* ptr = malloc(256);

    draw_map();

    free(ptr);
}

void multiple_malloc()
{
    puts(__FUNCTION__);
    void** ptr = malloc(256);

    for (int i = 0; i < 256; i++) {
        ptr[i] = malloc(rand() % (1024 * 8)); // max alloc is 8KB
    }

    draw_map();

    for (int i = 0; i < 256; i++) {
        free(ptr[i]);
    }

    free(ptr);
}

void empty_map()
{
    puts(__FUNCTION__);

    draw_map();
}


int main()
{
    single_malloc();
    multiple_malloc();
    empty_map();

    return 0;
}
