#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../funcs.h"

int cmd_pkill(char param[])
{
    int i = 1, n = 0;
    int process_count = 0;
    ksys_thread_t buf1k;
    unsigned PID = 0;

    if (!strlen(param))
    {
        puts(CMD_PKILL_HELP);
        return 0;
    }

    while (i != n)
    {
        n = _ksys_thread_info(&buf1k, i);
        if (!strnicmp(buf1k.name, param, 10))
        {
            PID = buf1k.pid;
            if (_ksys_kill_by_pid(PID))
            {
                printf(CMD_PKILL_NOT_KILL, PID);
            }
            else
            {
                printf(CMD_PKILL_KILL, PID);
            }
            process_count++;
        }
        i++;
    }

    if (!process_count)
    {
        puts(CMD_PKILL_NOT_FOUND);
    }

    return 0;
}
