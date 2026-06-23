#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "../locale/locale.h"
#include "cmd.h"

int cmd_help(char cmd[])
{
	int i;

	if (!strlen(cmd)) {
		int columns_max = 3;
		puts(CMD_HELP);
		printf(CMD_HELP_AVAIL, NUM_OF_CMD);
		for (i = 0; i < NUM_OF_CMD; i++)
		{
			printf("    %-12s", COMMANDS[i].name);
			if ((i) && ((i + 1) % columns_max == 0))
				puts("");
		}
		if ((i) % columns_max != 0)
			puts("");

		return true;
	}
	else {
		for (i = 0; i < NUM_OF_CMD; i++)
			if (!strcmp(cmd, HELPS[i].cmd))
			{
				puts(HELPS[i].str);
				return true;
			}

		printf(CMD_HELP_CMD_NOT_FOUND, cmd);
		printf(CMD_HELP_AVAIL, NUM_OF_CMD);
		for (i = 0; i < NUM_OF_CMD; i++)
			printf("    %s\n\r", COMMANDS[i].name);
	}

	return false;
}
