#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/ksys.h>

int cmd_rmdir(char dir[])
{
	char *temp = (char *)malloc(FILENAME_MAX);
	ksys70_t k70;
	unsigned result;

	if (NULL == dir || strlen(dir) == 0) {
		printf(CMD_RMDIR_USAGE);
		return true;
	}

	if ((0 == strcmp(dir, ".")) || (0 == strcmp(dir, "..")) || (0 == strcmp(cur_dir, "/"))) {
		return false;
	}

	k70.p00 = 8;
	k70.p04 = 0;
	// k70.p08 = 0;
	k70.p12 = 0;
	k70.p16 = 0;
	k70.p20 = 0;

	if ('/' == dir[0])
		k70.p21 = dir;
	else
	{
		strcpy(temp, cur_dir);
		if (temp[strlen(temp) - 1] != '/')
			strcat(temp, "/"); // add slash
		strcat(temp, dir);
		k70.p21 = temp;
	}

	if (!dir_check(temp))
		return false;

	result = _ksys70(&k70).status;

	free(temp);

	if (0 == result)
		return true;
	else
		return false;
}
