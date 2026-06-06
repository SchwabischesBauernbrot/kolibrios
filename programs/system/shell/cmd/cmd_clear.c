#include <stdio.h>
#include <stdbool.h>

int cmd_clear(char param[]) {
    printf("\033[H\033[J");
    return true;
}

