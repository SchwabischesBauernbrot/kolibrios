#ifndef SHELL_ADDITIONAL_FUNCS
#define SHELL_ADDITIONAL_FUNCS

#include <ctype.h>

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

#endif // SHELL_ADDITIONAL_FUNCS
