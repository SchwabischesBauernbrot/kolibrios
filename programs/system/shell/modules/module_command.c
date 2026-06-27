#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"
#include "parser.h"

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

int command_single_execute(char *cmd)
{
    trim(cmd);
    size_t space_idx = strcspn(cmd, " ");

    char *args = NULL;
    if (space_idx < strlen(cmd))
    {
        cmd[space_idx] = '\0';
        args = cmd + space_idx + 1;
    }

    if (args == NULL)
    {
        args = "";
    }

    for (int i = 0; i < NUM_OF_CMD; i++)
    {
        if (!strcmp(cmd, COMMANDS[i].name))
        {
            return COMMANDS[i].handler(args);
        }
    }

    if (-1 != alias_search(CMD))
    {
        strcpy(CMD, ALIASES + 64 * 1024 + 256 * alias_search(CMD));
        return command_execute();
    }

    return executable_run(cmd, args);
}

int command_execute()
{
    int count = 0;
    CommandNode *chain = parse_logical_chain(CMD, &count);

    if (!chain)
        return 1; // Защита памяти

    int last_status = 0;

    int skip_next = 0;

    for (int i = 0; i < count; i++)
    {
        // 1. Если на предыдущем шаге мы решили пропустить команду — пропускаем
        if (skip_next)
        {
            // Но нам нужно обновить логику пропуска для СЛЕДУЮЩЕЙ команды!
            // Если мы пропускаем команду внутри цепочки &&, то продолжаем пропускать,
            // пока не встретим оператор ||, который может прервать пропуск.
            if (chain[i].next_op == OP_OR)
            {
                skip_next = 0; // || дает шанс следующей команде выполниться
            }
            continue;
        }

        // 2. Выполняем команду, если её не нужно пропускать
        last_status = command_single_execute(chain[i].cmd_str);

        // 3. На основе результата текущей команды решаем, что делать со СЛЕДУЮЩЕЙ
        if (last_status != 0 && chain[i].next_op == OP_AND)
        {
            // Текущая упала (не 0), а следующая требует успеха (&&) -> пропускаем её
            skip_next = 1;
        }
        else if (last_status == 0 && chain[i].next_op == OP_OR)
        {
            // Текущая успешна (0), а следующая выполнится только при ошибке (||) -> пропускаем её
            skip_next = 1;
        }
        else
        {
            // В остальных случаях (успех + &&) или (ошибка + ||) следующую команду выполнять НАДО
            skip_next = 0;
        }
    }

    free_commands(chain, count);
    return last_status;
}
