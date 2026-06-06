#include <stdlib.h>
#include <stdbool.h>
#include "../globals.h"

int cmd_exit(char param[])
{
    free(ALIASES);
    exit(0);
    return true;
}

