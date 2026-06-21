#ifndef SHELL_TYPES_H
#define SHELL_TYPES_H

#include <stdbool.h>

typedef struct
{
	const char* name;
	const bool (*handler)(char param[]);
} command_t;


#endif // SHELL_TYPES_H