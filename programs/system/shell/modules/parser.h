#ifndef SHELL_CMD_PARSER_H
#define SHELL_CMD_PARSER_H

// Типы логических связей
typedef enum
{
    OP_NONE, // Конец цепочки
    OP_AND,  // &&
    OP_OR    // ||
} OpType;

// Структура для одной команды в цепочке
typedef struct
{
    char *cmd_str;  // Сама строка команды (например, "echo 'Hi'")
    OpType next_op; // Оператор, который идет СРАЗУ ПОСЛЕ нее
} CommandNode;

CommandNode *parse_logical_chain(const char *input, int *out_count);

#endif // SHELL_CMD_PARSER_H
