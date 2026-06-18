
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ksys.h>
#include "../program_console.h"
#include "../locale/locale.h"


int program_console(int pid) {
    char name[32];
    char *buffer;
    ksys_thread_t buf1k;
    int result;
    int i;
    char command;
    int size;
    int is_end;

    itoa(pid, name);
    strcat(name, "-SHELL");

    buffer = NULL;

    for (i = 0; i < 30;  i++) {
        result = _ksys_shm_open(name, KSYS_SHM_OPEN | KSYS_SHM_WRITE, 0, &buffer);
        if (buffer != NULL)
            break;

        _ksys_delay(2);
    }

    if (buffer == NULL)
        return 0;
    else
        size = result;

    is_end = 0;
    for (;;) {
        command = *(buffer);
    
        switch (command) {
            case SC_EXIT:
                *buffer = SC_OK;
                is_end = 1;
                break;
            
            case SC_OK:
                _ksys_delay(5);
                break;

            case SC_CLS:
                puts("\x1B[H\x1B[2J");
                *buffer = SC_OK;
                break;
                
            case SC_PUTC:
                printf("%c", *(buffer+1));
                *buffer = SC_OK;
                break;

            case SC_PUTS:
                printf("%s", buffer+1 );
                *buffer = SC_OK;
                break;
                    
            case SC_GETC:
                *(buffer+1) = (char) fgetc(stdin) ;
                *buffer = SC_OK;
                break;	

            case SC_GETS:
                fgets(buffer+1, size-2, stdin);
                *buffer = SC_OK;
                break;	
        
            case SC_PID:
                _ksys_thread_info(&buf1k, -1);
                memcpy(buffer+1, &buf1k.pid, sizeof(unsigned));
                *buffer = SC_OK;
                break;
                
            case SC_PING:
                *buffer = SC_OK;
                break;
                
            default:
                printf (CON_APP_ERROR);
                return 0;
        };
        if (is_end) {
            printf("\n\r");
            return 1;
        }
    } // for end
    return 9;
}

