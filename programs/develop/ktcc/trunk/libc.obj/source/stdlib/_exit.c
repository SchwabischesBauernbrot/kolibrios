#include <conio.h>
#include <sys/ksys.h>
#include <stdio.h>

void _exit(int status)
{
    if(status && status != 128)
    {
        printf("exit code: %d", status);
    }
    
    if (__con_is_load) {
        con_exit(status);
    }
    _ksys_exit();
}
