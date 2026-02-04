#include <conio.h>
#include <sys/ksys.h>
#include <stdio.h>

void _exit(int status)
{
    // return error and this is not abort
    if (status && status != 128) {
        fprintf(stderr, "exit code: %d\n", status);
    }

    if (__con_is_load) {
        con_exit(0);
    }
    _ksys_exit();
}
