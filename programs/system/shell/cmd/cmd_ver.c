#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../funcs.h"


void get_str_cpu_info(char *str)
{
    unsigned a, b, c, d;

    asm_inline(
        "cpuid"
        : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
        : "a"(0));

    str[0] = (b & 0x000000ff) >> 0;
    str[1] = (b & 0x0000ff00) >> 8;
    str[2] = (b & 0x00ff0000) >> 16;
    str[3] = (b & 0xff000000) >> 24;

    str[4] = (d & 0x000000ff) >> 0;
    str[5] = (d & 0x0000ff00) >> 8;
    str[6] = (d & 0x00ff0000) >> 16;
    str[7] = (d & 0xff000000) >> 24;

    str[8] = (c & 0x000000ff) >> 0;
    str[9] = (c & 0x0000ff00) >> 8;
    str[10] = (c & 0x00ff0000) >> 16;
    str[11] = (c & 0xff000000) >> 24;
    str[12] = '\0';
}

int cmd_ver(char param[])
{
    if (!strcmp(param, "kernel"))
    {
        char tmpstr[256];
        get_str_kernel_version(tmpstr, CMD_VER_FMT1, sizeof(tmpstr));
        printf(tmpstr);
        return true;
    }

    if (!strcmp(param, "cpu"))
    {
        char str[13];
        get_str_cpu_info(str);
        printf("%s\n\r", str);
        return true;
    }

    printf("  Shell v%s\n\r", SHELL_VERSION);
    return true;
}
