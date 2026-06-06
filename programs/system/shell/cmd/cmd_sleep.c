#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"

int cmd_sleep(char param[])
{
	int delay;
	if (!strlen(param))	{
		printf(CMD_SLEEP_USAGE);
		return true;
	}
	delay = atoi(param);
	_ksys_delay((unsigned)delay);
	return true;
}
