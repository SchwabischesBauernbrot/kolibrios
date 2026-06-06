#include <stdlib.h>
#include <stdbool.h>

int cmd_exit(char param[])
{
    free(ALIASES);
    exit(0);
    return true;
}

