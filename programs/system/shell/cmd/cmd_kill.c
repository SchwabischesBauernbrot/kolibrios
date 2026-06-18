#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ksys.h>
#include "../globals.h"

int cmd_kill(char param[])
{
	unsigned process;
	int result;
	int i;

	if (strlen(param) == 0)
	{
		printf(CMD_KILL_USAGE);
		return true;
	}

	if (!strcmp(param, "all"))
	{
		for (i = 2; i < 256; i++)
		{
			_ksys_kill_by_slot(i);
		}
		return true;
	}
	else
	{
		process = atoi(param);
		if (0 != process)
		{
			result = _ksys_kill_by_pid(process);
			if (result < 0)
				return false;
			else
				return true;
		}
	}
}
