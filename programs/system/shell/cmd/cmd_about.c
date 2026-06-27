#include <stdio.h>
#include "../globals.h"
#include "cmd.h"

int cmd_about(char param[]) {
    puts(CMD_ABOUT_MSG); 
    return 0;
}

