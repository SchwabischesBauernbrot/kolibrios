#include <stdlib.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "parser.h"



// Функция для удаления пробелов в начале и в конце выделенной строки
char *trim_spaces(char *str)
{
    // Удаляем пробелы с начала
    while (*str && isspace((unsigned char)*str))
    {
        str++;
    }
    if (*str == 0)
        return str;

    // Удаляем пробелы с конца
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end))
    {
        *end = '\0';
        end--;
    }
    return str;
}

void free_commands(CommandNode *nodes, int count)
{
    if (!nodes)
        return;
    for (int i = 0; i < count; i++)
    {
        free(nodes[i].cmd_str);
    }
    free(nodes);
}

CommandNode *parse_logical_chain(const char *input, int *out_count)
{
    int capacity = 4;
    int count = 0;
    CommandNode *nodes = malloc(capacity * sizeof(CommandNode));
    if (!nodes)
        return NULL;

    int len = strlen(input);

    char *tmp_buf = malloc(len + 1);
    if (!tmp_buf)
    {
        free(nodes);
        return NULL;
    }
    int buf_idx = 0;

    int in_single_quotes = 0;
    int in_double_quotes = 0;

    for (int i = 0; i <= len; i++)
    {
        if (i < len)
        {
            if (input[i] == '\'' && !in_double_quotes)
            {
                in_single_quotes = !in_single_quotes;
            }
            else if (input[i] == '"' && !in_single_quotes)
            {
                in_double_quotes = !in_double_quotes;
            }
        }

        int is_and = (!in_single_quotes && !in_double_quotes && i < len - 1 && input[i] == '&' && input[i + 1] == '&');
        int is_or = (!in_single_quotes && !in_double_quotes && i < len - 1 && input[i] == '|' && input[i + 1] == '|');
        int is_end = (i == len);

        if (is_and || is_or || is_end)
        {
            tmp_buf[buf_idx] = '\0';

            // Очищаем от пробелов по краям
            char *clean_cmd = trim_spaces(tmp_buf);

            if (strlen(clean_cmd) > 0)
            {
                if (count >= capacity)
                {
                    capacity *= 2;
                    CommandNode *tmp_nodes = realloc(nodes, capacity * sizeof(CommandNode));
                    if (!tmp_nodes)
                    {
                        free(tmp_buf);
                        free_commands(nodes, count);
                        return NULL;
                    }
                    nodes = tmp_nodes;
                }

                nodes[count].cmd_str = strdup(clean_cmd);

                if (is_and)
                    nodes[count].next_op = OP_AND;
                else if (is_or)
                    nodes[count].next_op = OP_OR;
                else
                    nodes[count].next_op = OP_NONE;

                count++;
            }

            buf_idx = 0;

            if (is_and || is_or)
            {
                i++;
            }
        }
        else
        {
            tmp_buf[buf_idx++] = input[i];
        }
    }

    free(tmp_buf);
    *out_count = count;
    return nodes;
}
