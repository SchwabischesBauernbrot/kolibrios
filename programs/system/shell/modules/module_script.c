#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"

int script_check(char file[])
{
    char buf[sizeof(script_sign)];

    _ksys_file_read(file, 0, sizeof(buf) - 1, buf); // sizeof(buf)-1 because needed `\0` in the end

    return !strcmp(buf, script_sign); // if we found the script signature
}

int script_run(char exec[], char args[])
{
    ksys_bdfe_t bdvk;
    unsigned result, i;
    unsigned long long filesize, pos;
    char *buf; // buffer, where script is copied

    result = _ksys_file_info(exec, &bdvk); // get file info
    if (0 != result)
        return false;

    filesize = bdvk.size; // get file size

    buf = malloc(filesize + 256); // may fail for over 4Gb file, but impossible case
    if (NULL == buf)
        return false;

    buf[filesize] = 0;

    result = _ksys_file_read(exec, 0, filesize, buf).status; // read file to the buffer
    if (0 != result)
    {
        free(buf);
        return false;
    }

    pos = 0;

    for (;;) // script processing
    {
        if (pos > filesize)
            break;

        for (i = 0;; i++) // reading a string
        {
            if ((0x0A == buf[pos]) || (0x0D == buf[pos]) || (0 == buf[pos]))
            {
                pos++;
                CMD[i] = '\0';
                break;
            }
            CMD[i] = buf[pos];
            pos++;
        }

        if (0 == strlen(CMD)) // empty string
            continue;

        if ('#' == CMD[0]) // comment
            continue;

        command_execute();
    }

    free(buf);
    return true;
}
