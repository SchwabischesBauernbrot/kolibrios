#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"
#include "../funcs.h"

int cmd_mv(char param[])
{
    char *argv[100];
    int argc;
    char filename_in[FILENAME_MAX];
    char filename_out[FILENAME_MAX];
    char *buffer = NULL;

    ksys_bdfe_t bdvk;

    unsigned long long filesize;
    unsigned result = 1;
    int buf_size;

    argc = parameters_prepare(param, argv);

    /*
    argv[0] - path (abs or rel) to file
    argv[1] - new location: path (abs or rel) to dir or file
    */

    if (argc != 2)
    {
        printf(CMD_MV_USAGE);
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

    if (strcmp(filename_in, filename_out) == 0)
    { // if source file and destination file are same then exist with success
        result = 0;
        goto lbl_exit;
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
                if(fread(buffer, buf_size, 1, in) == 1)
                {
                    result = !(fwrite(buffer, buf_size, 1, out) == 1);
                    remove(filename_in);
                }
            }
        }
    }

    if(in)
        fclose(in);
    if(out)
        fclose(out);

lbl_exit:

    parameters_free(argc, argv);

    return (result == 0);
}