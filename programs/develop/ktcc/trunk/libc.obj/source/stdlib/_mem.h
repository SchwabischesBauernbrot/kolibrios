#ifndef _LIBC_STDLIB__MEM_
#define _LIBC_STDLIB__MEM_

#include <stddef.h>

struct mem_node {
    // сколько свободно
    size_t free;

    // Размер блока
    size_t size;

    struct mem_node* last;
    struct mem_node* next;
};

// блок выделенной памяти
struct mem_block {
    size_t size; // сколько было полученно памяти
};

// получить указатель на данные ноды
#define GET_MEM_NODE_PTR(node) (char*)((char*)(node) + sizeof(struct mem_node))

// Является ли блок сейчас пустым
#define MEM_NODE_IS_FREE(node) (node->free == node->size)

// Поулчить кол-во занятой памяти в ноде
#define GET_MEM_NODE_USED_MEM(node) (node->size - node->free)

// получить заголовок из указателя на данные
#define GET_MEM_NODE_HEADER(ptr) ((struct mem_node*)((char*)ptr - sizeof(struct mem_node)))

// проверить находятся ли ноды в одном блоке.
// Если они в одном блоке, то получаестя они должны идти друг за другом
#define MEM_NODES_ARE_IN_ONE_BLOCK(left, right) (GET_MEM_NODE_PTR(left) + left->size == (char*)right)

// Размер блока
#define ALLOC_BLOCK_SIZE 4096

static struct mem_node* __mem_node = NULL;

#endif // _LIBC_STDLIB_MEM_
