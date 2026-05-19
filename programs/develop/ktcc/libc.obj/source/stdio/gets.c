#include <stdio.h>
#include <string.h>
#include "conio.h"
#include <errno.h>

char* gets_s(char* str, size_t n)
{
    if (str == NULL || n == 0 || n > (size_t)INT_MAX) {
        if (str && n > 0) {
            str[0] = '\0';
        }
        errno = EINVAL;
        return NULL;
    }

    con_init();

    if (con_gets(str, n) == 0) {
        str[0] = '\0';
        errno = EIO;
        return NULL;
    }

    size_t str_len = strlen(str);

    if (str_len > 0 && str[str_len - 1] == '\n') {
        str[str_len - 1] = '\0';
    }

    return str;
}

char* _gets(char* str)
{
    return gets(str);
}
