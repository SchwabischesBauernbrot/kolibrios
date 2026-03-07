#include <shell_api.h>
#include <string.h>

void shell_puts(const char *str)
{
    __shell_init();
    shell_write_string(str, strlen(str));
    __SHELL_WAIT();
}