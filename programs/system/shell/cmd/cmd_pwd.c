#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "../globals.h"

int cmd_pwd(char param[]) {
    printf ("  %s%c\n\r", cur_dir, cur_dir[strlen(cur_dir)-1]=='/'?' ':'/' );
    return true;
}

