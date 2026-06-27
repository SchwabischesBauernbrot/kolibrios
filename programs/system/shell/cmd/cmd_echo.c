#include <stdio.h>
#include <stdbool.h>
#include "../globals.h"

int cmd_echo(char text[])
{ 
	puts(text);
	return 0;
}
