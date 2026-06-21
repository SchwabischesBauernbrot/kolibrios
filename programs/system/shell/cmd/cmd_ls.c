#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/dirent.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../funcs.h"

#define TERMINAL_WIDTH 80

#define COLOR_RESET "\x1b[0m"
#define COLOR_DIR "\x1b[1;34m"
#define COLOR_EXEC "\x1b[1;32m"
#define COLOR_ARCH "\x1b[1;31m"

#define ALLOC_FILES_COUNT 64

enum LS_FLAGS
{
	ALL = 1 << 1,
	LIST = 1 << 2,
	COLOR = 1 << 3,
	HUMAN = 1 << 4
};

typedef struct
{
	char *name;
	unsigned char type;
	size_t size;
} FileInfo;

static const char *get_color(const char *name, unsigned char type)
{
	if (type == IS_FOLDER)
	{
		return COLOR_DIR;
	}

	int len = strlen(name);
	if (len > 4 && (strcmp(name + len - 4, ".zip") == 0 ||
					strcmp(name + len - 4, ".tar") == 0 ||
					strcmp(name + len - 4, ".gz") == 0))
	{
		return COLOR_ARCH;
	}

	if (len > 3 && strcmp(name + len - 3, ".sh") == 0)
	{
		return COLOR_EXEC;
	}

	return COLOR_RESET;
}

static void format_size(char *buf, size_t len, long long bytes, bool human)
{
	if (!human)
	{
		sprintf(buf, "%lld", bytes);
		return;
	}

	const char *units[] = {"B", "K", "M", "G", "T", "P", "E", "Z", "Y"};
	int i = 0;
	double d_bytes = bytes;

	while (d_bytes >= 1024 && i < sizeof(units) / sizeof(*units))
	{
		d_bytes /= 1024;
		i++;
	}

	if (i == 0)
		sprintf(buf, "%lld%s", bytes, units[i]);
	else
		sprintf(buf, "%.1f%s", d_bytes, units[i]);
}

#define CMD_LS_EXIT                          \
	{                                        \
		for (int i = 0; i < file_count; i++) \
		{                                    \
			free(files[i].name);             \
		}                                    \
		free(files);                         \
	}

int cmd_ls(char args[])
{
	FileInfo *files = malloc(ALLOC_FILES_COUNT * sizeof(FileInfo));
	int file_count = 0;
	int max_len = 0;
	unsigned flags = 0;
	char path[FILENAME_MAX] = ".";

	{
		char *args_copy = strdup(args);
		char *token = strtok(args_copy, " ");

		while (token != NULL)
		{
			if (token[0] == '-')
			{
				for (int i = 1; token[i] != '\0'; i++)
				{
					switch (token[i])
					{
					case 'a':
						flags |= ALL;
						break;
					case 'l':
						flags |= LIST;
						break;
					case 'h':
						flags |= HUMAN;
						break;
					default:
						break;
					}
				}
			}
			else
			{
				strncpy(path, token, sizeof(path) - 1);
			}
			token = strtok(NULL, " ");
		}
		free(args_copy);
	}

	fix_path(path);

	{
		struct dirent *entry;
		DIR *dir = opendir(path);
		if (dir == NULL)
		{
			CMD_LS_EXIT;
			return false;
		}

		while ((entry = readdir(dir)) != NULL)
		{
			if (!(flags & ALL) && entry->d_name[0] == '.')
			{
				continue;
			}

			if ((flags & ALL) && (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0))
			{
				continue;
			}

			files[file_count].name = strdup(entry->d_name);
			files[file_count].type = entry->d_type;
			files[file_count].size = 0;

			if (flags & LIST)
			{
				char full_path[FILENAME_MAX];
				ksys_bdfe_t data;

				snprintf(full_path, sizeof(full_path), "%s%s", path, entry->d_name);

				if (_ksys_file_info(full_path, &data) != KSYS_FS_ERR_SUCCESS)
				{
					CMD_LS_EXIT;
					closedir(dir);
					return false;
				}
				files[file_count].size = data.size;
			}

			int len = strlen(files[file_count].name);
			if (len > max_len)
				max_len = len;

			file_count++;

			if (file_count >= ALLOC_FILES_COUNT)
			{
				FileInfo *tmp = realloc(files, (file_count + ALLOC_FILES_COUNT) * sizeof(FileInfo));
				if (tmp == NULL)
				{
					CMD_LS_EXIT;
					closedir(dir);
					return false;
				}
				files = tmp;
			}
		}
		closedir(dir);

		if (file_count == 0)
		{
			CMD_LS_EXIT;
			return true;
		}
	}

	int col_width = max_len + 2;
	int cols = TERMINAL_WIDTH / col_width;
	if (cols == 0)
		cols = 1;

	int rows = (file_count + cols - 1) / cols;

	if (flags & LIST)
	{
		for (int i = 0; i < file_count; i++)
		{
			char size_buf[64];
			format_size(size_buf, sizeof(size_buf), files[i].size, (flags & HUMAN));

			printf("%7s ", size_buf);

			printf("%s%s%s\n", get_color(files[i].name, files[i].type), files[i].name, COLOR_RESET);
		}
	}
	else
	{
		int col_width = max_len + 2;
		int cols = TERMINAL_WIDTH / col_width;
		if (cols == 0)
			cols = 1;

		int rows = (file_count + cols - 1) / cols;

		for (int r = 0; r < rows; r++)
		{
			for (int c = 0; c < cols; c++)
			{
				int index = c * rows + r;
				if (index < file_count)
				{
					printf("%s%s%s"
						   "%*s",
						   get_color(files[index].name, files[index].type), files[index].name, COLOR_RESET, col_width - strlen(files[index].name), "");
				}
			}
			printf("\n");
		}
	}

	CMD_LS_EXIT;
	return true;
}