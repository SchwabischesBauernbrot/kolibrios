/* Copyright (C) 2021 Logaev Maxim (turbocat2001), GPLv2 */

#include <stdlib.h>
#include <sys/ksys.h>
#include "_mem.h"

static void __close_all()
{

}

static void __delete_all_tmp()
{

}

static void __free_all_mem()
{
    struct mem_node* current_node = __mem_node;

    while (current_node != NULL)
    {
        struct mem_node* tmp = current_node;
        current_node = current_node->next;

        free(GET_MEM_NODE_PTR(tmp));
    }
}

void exit(int status)
{
    _ksys_debug_puts("exit\n");
    __run_atexit();
    __close_all();
    __delete_all_tmp();
    __free_all_mem();
    

    _exit(status);
}
