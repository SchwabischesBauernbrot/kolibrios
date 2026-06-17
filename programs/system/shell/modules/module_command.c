#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"

void command_history_add()
{
    int i;

    if ('\0' == CMD[0])
        return;

    CMD_NUM = -1;

    for (i = 0; i < CMD_HISTORY_NUM_REAL; i++)
        if (0 == strcmp(CMD_HISTORY[i], CMD))
            return;

    for (i = CMD_HISTORY_NUM_REAL; i > 0; i--)
        strcpy(CMD_HISTORY[i], CMD_HISTORY[i - 1]);

    strcpy(CMD_HISTORY[0], CMD);

    if (CMD_HISTORY_NUM_REAL < CMD_HISTORY_NUM - 1)
        CMD_HISTORY_NUM_REAL++;
}

void command_get()
{
    fgets(CMD, sizeof(CMD), stdin);

    command_history_add();
}

int command_get_cmd(char cmd[])
{
    unsigned i, len;
    int quote = 0;

    if (CMD[0] == '"')
        quote = 1;

    if (quote == 0)
    {
        for (i = 0;; i++)
        {
            cmd[i] = CMD[i];
            if (0 == cmd[i])
                return i;
            if (iswhite(cmd[i]))
            {
                cmd[i] = '\0';
                break;
            }
        }
        return i + 1;
    }
    else
    {
        len = 0;
        for (i = 1;; i++)
        {
            cmd[len] = CMD[i];
            if (0 == cmd[len])
            {
                i--;
                break;
            }
            if (cmd[len] == '"')
            {
                cmd[len] = '\0';
                break;
            }
            len++;
        }
        trim(cmd);
        return i + 1;
    }
}

typedef int (*handler1_t)(char *arg);

void command_execute()
{
    char cmd[256];
    char args[256];
    unsigned arg;
    int i;
    int result;

    trim(CMD);
    arg = command_get_cmd(cmd);

    if (!strlen(cmd))
        return;

    strcpy(args, CMD + arg);
    trim(args);

    for (i = 0; i < NUM_OF_CMD; i++)
    {
        if (!strcmp(cmd, COMMANDS[i].name))
        {
            result = ((handler1_t)COMMANDS[i].handler)(args);
            if (result == false)
            {
                printf(UNKNOWN_CMD_ERROR);
            }
            return;
        }
    }

    if (-1 != alias_search(CMD))
    {
        strcpy(CMD, ALIASES + 64 * 1024 + 256 * alias_search(CMD));
        command_execute();
        return;
    }

    executable_run(cmd, args);
}
