#ifndef SHELL_ADDITIONAL_FUNCS
#define SHELL_ADDITIONAL_FUNCS

#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include <sys/ksys.h>

//--------
inline static int strnicmp(const char *s1, const char *s2, size_t n)
{
    if (n == 0)
    {
        return 0;
    }

    const unsigned char *p1 = (const unsigned char *)s1;
    const unsigned char *p2 = (const unsigned char *)s2;

    while (n > 0)
    {
        int c1 = tolower(*p1);
        int c2 = tolower(*p2);

        if (c1 != c2)
        {
            return c1 - c2;
        }

        if (*p1 == '\0')
        {
            break;
        }

        p1++;
        p2++;
        n--;
    }

    return 0;
}
//--------

inline static void get_str_meminfo(char *str)
{
    unsigned mem_all_mib = _ksys_get_full_ram() / 1024;
    unsigned mem_free_mib = _ksys_get_ram_size() / 1024;
    sprintf(str, "%uMiB / %uMiB", mem_all_mib - mem_free_mib, mem_all_mib);
}

inline static void get_str_kernel_version(char *str, const char *fmt, size_t str_len)
{
    ksys_kernel_version_t kv;
    char str_offset[256] = "";
    char str_dbgtag[256] = "";
    char str_cmtid[256] = "";

    _ksys_get_kernel_version(&kv);

    if (kv.commit_count)
        snprintf(str_offset, sizeof(str_offset), "+%u", kv.commit_count);

    if (kv.debug_label)
        snprintf(str_dbgtag, sizeof(str_dbgtag), "-%c", kv.debug_label);

    if (kv.commit_id)
        snprintf(str_cmtid, sizeof(str_cmtid), " (%08x)", kv.commit_id);

    snprintf(str, str_len, fmt, kv.a, kv.b, kv.c, kv.d,
             str_offset, str_dbgtag, str_cmtid, kv.ABI_low, kv.ABI_high);
}

inline static int file_check(char file[])
{
    ksys_bdfe_t data;
    return _ksys_file_info(file, &data) == 0;
}

inline static bool dir_is_disk(const char *str)
{
    size_t len = strlen(str);
    bool has_slash = false;

    if (str[0] != '/')
    {
        return false;
    }
    else
    {
        has_slash = true;
    }

    for (size_t i = 1; i < len - 1; i++)
    {
        if (str[i] == '/')
        {
            return false;
        }
    }

    if (len > 1 && str[len - 1] == '/')
    {
        has_slash = true;
    }

    return has_slash;
}

/// just checks, if dir[] is really a directory
inline static int dir_check(char dir[])
{
    if (strcmp(dir, "/") == 0 ) // skip if dir is root or disk
    {
        return true;
    }

    ksys_bdfe_t data;

    int status = _ksys_file_info(dir, &data);

    if(dir_is_disk(dir)) // if disk just check that it exist
    {
        return status == 0;
    }

    // 0b10000 - is dir
    // 0b01000 - is volume label
    return (status == 0 && (data.attributes & (0b10000 | 0b01000)));
}

inline static void fix_path(char* path)
{
    if(path[strlen(path)-1]!='/')
        strcat(path, "/");
}

#endif // SHELL_ADDITIONAL_FUNCS
