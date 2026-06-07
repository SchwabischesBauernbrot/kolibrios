
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <limits.h>

int vfprintf(FILE* file, const char* format, va_list arg)
{
    char buf[STDIO_MAX_MEM];
    char* write_buff = buf;
    int printed = 0;
    size_t rc = 0;
    va_list arg_copy;

    if (!file) {
        errno = EBADF;
        return -1;
    }

    if (!format) {
        errno = EINVAL;
        return -1;
    }

    va_copy(arg_copy, arg);
    printed = vsnprintf(buf, sizeof(buf), format, arg_copy);
    va_end(arg_copy);

    if (printed == -1) {
        errno = EILSEQ;
        return -1;
    }

    if (printed >= STDIO_MAX_MEM) {
        write_buff = malloc(printed + 1);
        if (!write_buff) {
            errno = ENOMEM;
            return -1;
        }

        va_copy(arg_copy, arg);
        printed = vsnprintf(write_buff, ((size_t)printed) + 1, format, arg_copy);
        va_end(arg_copy);

        if (printed == -1) {
            free(write_buff);
            errno = EILSEQ;
            return -1;
        }
    }

    rc = fwrite(write_buff, sizeof(char), printed, file);

    if (buf != write_buff) {
        free(write_buff);
    }

    if (rc < printed || rc > INT_MAX) {
        errno = EIO; 
        return -1;
    }

    return (int)rc;
}
