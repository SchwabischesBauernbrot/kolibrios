#include <stdio.h>
#include <stdbool.h>
#include "../globals.h"

int cmd_echo(char text[])
{ 
	printf("%s" ENDL, text);
	return true;
}
