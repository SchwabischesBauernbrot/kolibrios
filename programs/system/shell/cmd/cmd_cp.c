#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"
#include "../funcs.h"

int cmd_cp(char param[])
{
    char *argv[100];
    int argc;
    char filename_in[FILENAME_MAX];
    char filename_out[FILENAME_MAX];
    char *buffer = NULL;

    unsigned long long filesize;
    unsigned result, buf_size;

    argc = parameters_prepare(param, argv);

    if (argc != 2)
    {
        printf(CMD_CP_USAGE);
        parameters_free(argc, argv);
        return true;
    }

    if (argv[0][0] != '/')
    {
        strcpy(filename_in, cur_dir);
        if (filename_in[strlen(filename_in) - 1] != '/')
        {
            strcat(filename_in, "/"); // add slash
        }
        strcat(filename_in, argv[0]);
    }
    else
    {
        strcpy(filename_in, argv[0]);
    }
    // -----
    if (argv[1][0] != '/')
    {
        strcpy(filename_out, cur_dir);
        if (filename_out[strlen(filename_out) - 1] != '/')
        {
            strcat(filename_out, "/"); // add slash
        }
        strcat(filename_out, argv[1]);
    }
    else
    {
        strcpy(filename_out, argv[1]);
    }

    // add ability to use directory as destination
    if (dir_check(filename_out))
    {
        char *fname = strrchr(filename_in, '/') + 1; // always exist, as we add curdir
        if (filename_out[strlen(filename_out) - 1] != '/')
        {
            strcat(filename_out, "/"); // add slash
        }
        strcat(filename_out, fname);
    }

    FILE *in = fopen(filename_in, "rb");
    FILE *out = fopen(filename_out, "wb");

    if (in && out)
    {
        fseek(in, 0, SEEK_END);
        buf_size = ftell(in);
        rewind(in);

        if (buf_size > 0)
        {
            buffer = malloc(buf_size);
            if (buffer)
            {
                if (fread(buffer, buf_size, 1, in) == 1)
                {
                    result = !(fwrite(buffer, buf_size, 1, out) == 1);
                }
            }
        }
    }

lbl_exit:

    if (in)
        fclose(in);
    if (out)
        fclose(out);

    parameters_free(argc, argv);

    if (buffer)
        free(buffer);

    return (result == 0);
}
