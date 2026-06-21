#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "../globals.h"
#include "../prototypes.h"
#include "../funcs.h"

int cmd_rm(char file[])
{
	char *temp;
	unsigned result;

	if (NULL == file || strlen(file) == 0)
	{
		printf(CMD_RM_USAGE);
		return true;
	}

	if ('/' == file[0])
	{
		temp = file;

		if (!file_check(temp))
		{
			return false;
		}
	}
	else
	{
		temp = (char*)malloc(FILENAME_MAX);
		*temp='\0';

		strcpy(temp, cur_dir);
		if (temp[strlen(temp) - 1] != '/')
			strcat(temp, "/"); // add slash
		strcat(temp, file);

		if (!file_check(temp))
		{
			return false;
		}
	}

	result = remove(temp);

	if(temp != file)
		free(temp);

	return 0 == result;
}
