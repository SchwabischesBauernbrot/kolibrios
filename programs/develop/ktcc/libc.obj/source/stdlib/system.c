#include <stdlib.h>
#include <sys/ksys.h>
#include <stdio.h>
#include <string.h>

int system(const char *cmd)
{
    return _ksys_exec("/sys/SHELL", cmd);
}
