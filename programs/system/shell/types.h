#ifndef SHELL_TYPES_H
#define SHELL_TYPES_H

typedef struct
{
	const char* name;
	const char* help;
	const void* handler;
} command_t;

#endif // SHELL_TYPES_H