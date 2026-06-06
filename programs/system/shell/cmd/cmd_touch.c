#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <sys/ksys.h>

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

		if (!file_check(temp))
			k70.p00 = 2;
		else
			k70.p00 = 3;
	}
	else
	{
		strcpy(temp, cur_dir);
		if (temp[strlen(temp) - 1] != '/')
			strcat(temp, "/"); // add slash
		strcat(temp, file);
		if (!file_check(temp))
			k70.p00 = 2;
		else
			k70.p00 = 3;
	}

	k70.p04 = 0;
	// k70.p08 = 0;
	k70.p12 = 0;
	k70.p16 = 0;
	k70.p20 = 0;
	k70.p21 = temp;

	// printf("try to touch [%s], fn70(%d)\n\r", temp, k70.p00);

	result = _ksys70(&k70).status;

	free(temp);

	if (0 == result)
		return true;
	else
		return false;
}
