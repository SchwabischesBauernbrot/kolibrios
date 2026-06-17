#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#include "../globals.h"
#include "../prototypes.h"

int cmd_more(char file[])
{
	char buf[4096];
	size_t bytes_read;
	
	if (file == NULL || strlen(file) < 1)
	{
		printf(CMD_MORE_USAGE);
		return true;
	}

	char *temp = (char *)malloc(FILENAME_MAX);
	if (!temp) 
	{
		printf("Fail alloc mem\n\r");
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
			strcat(temp, "/");
		strcat(temp, file);
	}

	FILE *f = fopen(temp, "rb"); 
	if (!f)
	{
		file_not_found(file);
		free(temp);
		return false;
	}

	free(temp);

	while ((bytes_read = fread(buf, 1, sizeof(buf), f)) > 0)
	{
		char *ptr = buf;
		char *esc_pos;
		size_t remaining = bytes_read;

		while ((esc_pos = memchr(ptr, 27, remaining)) != NULL)
		{
			*esc_pos = '^'; 
			
			size_t offset = esc_pos - ptr + 1;
			ptr += offset;
			remaining -= offset;
		}

		fwrite(buf, 1, bytes_read, stdout);
	}

	fclose(f);
	printf("\n\r");

	return true;
}
