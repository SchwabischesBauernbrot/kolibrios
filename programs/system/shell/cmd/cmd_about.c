#include <stdio.h>
#include <stdbool.h>
#include "../globals.h"

int cmd_about(char param[]) {
    printf(CMD_ABOUT_MSG, SHELL_VERSION); 
    return true;
}

