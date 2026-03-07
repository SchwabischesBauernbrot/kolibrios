#include <shell_api.h>

void shell_putc(char c)
{
    __shell_init();
    *(__shell_shm+1) = c;
    *__shell_shm = SHELL_PUTC;
    __SHELL_WAIT();
}