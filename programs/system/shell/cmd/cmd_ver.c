#include <sys/ksys.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/ksys.h>
#include "../globals.h"

void get_str_kernel_version(char *str, const char *fmt, size_t str_len)
{
    ksys_kernel_version_t kv;

    _ksys_get_kernel_version(&kv);
    char str_offset[256] = {'\0'};
    if (kv.commit_count)
        sprintf(str_offset, "+%u", kv.commit_count);
    char str_dbgtag[256] = {'\0'};
    if (kv.debug_label)
        sprintf(str_dbgtag, "-%c", kv.debug_label);
    char str_cmtid[256] = {'\0'};
    if (kv.commit_id)
        sprintf(str_cmtid, " (%08x)", kv.commit_id);

    snprintf(str, str_len, fmt, kv.a, kv.b, kv.c, kv.d,
            str_offset, str_dbgtag, str_cmtid, kv.ABI_low, kv.ABI_high);
}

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
