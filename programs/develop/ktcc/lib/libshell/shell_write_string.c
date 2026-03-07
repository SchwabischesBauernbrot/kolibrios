#include <shell_api.h>
#include <string.h>

void shell_write_string(const char *s, size_t len)
{
    __shell_init();
    if (__shell_is_init == __SHELL_INIT_OK)
    {
        if (len > SHELL_SHM_MAX - 1)
        {
            shell_write_string(s, SHELL_SHM_MAX - 1);   // выводит что можно вывести
            shell_write_string(s + (SHELL_SHM_MAX - 1), len - (SHELL_SHM_MAX - 1)); // выводит всё что осталось
        }
        else
        {
            memset(__shell_shm, 0, SHELL_SHM_MAX);
            memcpy(__shell_shm + 1, s, len);
            *__shell_shm = SHELL_PUTS;
            __SHELL_WAIT();
        }
    }
}
