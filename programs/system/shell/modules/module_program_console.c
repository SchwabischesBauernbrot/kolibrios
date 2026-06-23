
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ksys.h>
#include "../program_console.h"
#include "../locale/locale.h"

#define MAX_ATTEMPTS_TO_OPEN_BUFFER 30

// delay in 1/100 sec
#define MAX_DELAY_TO_OPEN_BUFFER 60

int program_console(int pid)
{
    char name[32];
    char *buffer;
    ksys_thread_t thread_info;
    int result;
    int i;
    int size;
    int is_end;

    itoa(pid, name);
    strcat(name, "-SHELL");

    buffer = NULL;

    for (i = 0; i < MAX_ATTEMPTS_TO_OPEN_BUFFER; i++)
    {
        result = _ksys_shm_open(name, KSYS_SHM_OPEN | KSYS_SHM_WRITE, 0, &buffer);
        if (buffer != NULL)
            break;

        _ksys_delay(MAX_DELAY_TO_OPEN_BUFFER / MAX_ATTEMPTS_TO_OPEN_BUFFER);
    }

    if (buffer == NULL)
        return 0;
    else
        size = result;

    is_end = 0;
    for (;;)
    {
        char command = *(buffer);

        switch (command)
        {
        case SC_EXIT:
            *buffer = SC_OK;
            is_end = 1;
            break;

        case SC_OK:
            _ksys_thread_yield();
            break;

        case SC_CLS:
            printf("\x1B[H\x1B[2J");
            *buffer = SC_OK;
            break;

        case SC_PUTC:
            putc(*(buffer + 1));
            *buffer = SC_OK;
            break;

        case SC_PUTS:
            printf("%s", buffer + 1);
            *buffer = SC_OK;
            break;

        case SC_GETC:
            *(buffer + 1) = (char)fgetc(stdin);
            *buffer = SC_OK;
            break;

        case SC_GETS:
            fgets(buffer + 1, size - 2, stdin);
            *buffer = SC_OK;
            break;

        case SC_PID:
            _ksys_thread_info(&thread_info, -1);
            memcpy(buffer + 1, &thread_info.pid, sizeof(thread_info.pid));
            *buffer = SC_OK;
            break;

        case SC_PING:
            *buffer = SC_OK;
            break;

        default:
            puts(CON_APP_ERROR);
            return 0;
        };
        if (is_end)
        {
            puts("");
            return 1;
        }
    } // for end
    return 9;
}
