#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"
#include "../funcs.h"

int cmd_touch(char file[])
{
	ksys70_t k70;
	char *temp = (char *)malloc(FILENAME_MAX);
	unsigned result;

	if (NULL == file || strlen(file) == 0)
	{
		printf(CMD_TOUCH_USAGE);
		return true;
	}

	if ((0 == strcmp(file, ".")) || (0 == strcmp(file, "..")) || (0 == strcmp(cur_dir, "/")))
	{
		return false;
	}

	if ('/' == file[0])
	{
		strcpy(temp, file);
	}
	else
	{
		strcpy(temp, cur_dir);
		if (temp[strlen(temp) - 1] != '/')
			strcat(temp, "/"); // add slash
		strcat(temp, file);
	}

	// printf("try to touch [%s], fn70(%d)\n\r", temp, k70.p00);

	if (!file_check(temp))
		result = _ksys_file_create(temp);
	else
		result = _ksys_file_write(temp, 0, 0, NULL).status;

	free(temp);

	if (0 == result)
		return true;
	else
		return false;
}
