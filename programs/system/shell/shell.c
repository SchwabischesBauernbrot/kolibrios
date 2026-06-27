#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/dir.h>
#include <sys/ksys.h>
#include "globals.h"
#include "prototypes.h"
#include "funcs.h"

void dir_truncate(char dir[])
{
    int i;
    i = strlen(dir) - 1;
    for (;; i--)
    {
        if ('/' == dir[i])
        {
            dir[i + 1] = 0;
            break;
        }
    }
}

void get_file_dir_loc(char *filepath, char *dir_path)
{
    char *res = strrchr(filepath, '/');
    if (res == 0)
    {
        dir_path[0] = '\0';
        return;
    }
    size_t pos = res - filepath;
    strncpy(dir_path, filepath, pos);
    dir_path[pos] = '\0';
}

void file_not_found(char file[])
{
    printf(FILE_NOT_FOUND_ERROR, file);
}

int iswhite(char c) { return ((' ' == c) || ('\t' == c) || (13 == c) || (10 == c)); }

void trim(char string[])
{
    int i, j;

    for (i = 0;; i++)
        if (!iswhite(string[i]))
            break;
    j = 0;
    for (;; i++, j++)
    {
        string[j] = string[i];
        if ('\0' == string[i])
            break;
    }

    for (i = 0;; i++)
        if ('\0' == string[i])
            break;
    i--;
    for (; i > 0; --i)
        if (iswhite(string[i]))
            string[i] = '\0';
        else
            break;
}

// entry point
int main(int argc, char **argv)
{
    init_locale();

    int i = 1;

    bool interactive = (argc == 1);

#define CHECK_ARG(arg) strcmp(argv[i], arg) == 0
    while (i < argc && argv[i][0] == '-')
    {
        if (CHECK_ARG("-v"))
        {
            i++;
        }
        else if (CHECK_ARG("-c"))
        {
            i++;
            break;
        }
        else if (CHECK_ARG("-i"))
        {
            i++;
            interactive = true;
        }
        else if (CHECK_ARG("--version"))
        {
            cmd_ver("");
            return 0;
        }
        else if (CHECK_ARG("--help"))
        {
            cmd_help("");

            return 0;
        }
        else
        {
            fprintf(stderr, "unknow flag: %s\n", argv[i]);
            return 1;
        }
    }
#undef CHECK_ARG

    for (; i < argc; i++)
    {
        strcat(cmdline, argv[i]);
        if (i != argc - 1)
        {
            strcat(cmdline, " ");
        }
    }

    printf("\033]0;%s\007", "SHELL " SHELL_VERSION);

    // printf("argc = %d\ncmdline = '%s'\n", argc, cmdline);

    // strcpy(cur_dir, PATH);
    // dir_truncate(cur_dir);
    getcwd(cur_dir, sizeof(cur_dir));
    // printf("curdir %s\n", cur_dir);

    // con_set_cursor_height(con_get_font_height() - 1);

    ALIASES = malloc(128 * 1024);

    if (!cmdline || cmdline[0] == 0)
    {
        strcpy(CMD, argv[0]);
        dir_truncate(CMD);
        strcat(CMD, ".shell");
        if (!file_check(CMD))
            strcpy(CMD, "/sys/settings/.shell");
    }
    else
    {
        if (cmdline[0] == '/')
        {
            strcpy(cur_dir, cmdline);
            *(strrchr(cur_dir, '/') + 1) = 0;
        }
        strcpy(CMD, cmdline);
    }

    do
    {
        int err = command_execute();
        if (err)
        {
            printf("Exit code %d\n", err);
        }

        if (interactive)
        {
            // printf("\033[32;1m");
            printf("# ");
            // printf("\033[0m");
            command_get();
        }
    } while (interactive);

    return 0;
}
