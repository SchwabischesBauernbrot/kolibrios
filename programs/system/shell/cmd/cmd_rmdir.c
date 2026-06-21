#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/dir.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"
#include "../funcs.h"

int cmd_rmdir(char dir[])
{
	char *temp;
	unsigned result;

	if (NULL == dir || strlen(dir) == 0) {
		printf(CMD_RMDIR_USAGE);
		return true;
	}

	if ((0 == strcmp(dir, ".")) || (0 == strcmp(dir, "..")) || (0 == strcmp(cur_dir, "/"))) {
		return false;
	}

	if ('/' == dir[0])
		temp = dir;
	else
	{
		temp = (char *)malloc(FILENAME_MAX);
		*temp = '\0';

		strcpy(temp, cur_dir);
		if (temp[strlen(temp) - 1] != '/')
			strcat(temp, "/"); // add slash
		strcat(temp, dir);
	}

	if (!dir_check(temp))
		return false;

	result = rmdir(temp);

	if(temp != dir)
		free(temp);

	return 0 == result;
}
