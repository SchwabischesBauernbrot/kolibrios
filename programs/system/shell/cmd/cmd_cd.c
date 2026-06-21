#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <sys/dir.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"
#include "../funcs.h"

int cmd_cd(char directory[])
{
	char temp[FILENAME_MAX] = "";
	char *dir = directory;
	unsigned result;

	if (NULL == dir)
	{
		puts(CMD_CD_USAGE);
		return true;
	}

	fix_path(dir);

	if (0 == strcmp(dir, "./"))
		return true;

	if (0 == strcmp(dir, "../") && (0 != strcmp(cur_dir, "/")))
	{
		cur_dir[strlen(cur_dir) - 1] = '\0';
		dir_truncate(cur_dir);
		setcwd(cur_dir);
		return true;
	}

	if ('/' != dir[0])
	{
		strcpy(temp, directory);

		// strcpy(dir, cur_dir);
		fix_path(cur_dir);

		snprintf(temp, sizeof(temp), "%s%s", cur_dir, dir);

		dir = temp;
	}

	if (dir_check(dir))
	{
		strcpy(cur_dir, dir);
		setcwd(cur_dir);
		return true;
	}

	return false;
}
