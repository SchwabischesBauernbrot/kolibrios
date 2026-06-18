#ifndef SHELL_GLOBALS_H
#define SHELL_GLOBALS_H

#include <stdio.h>

/// ===========================================================

#include "locale/locale.h"
#include "cmd/cmd.h"

/// ===========================================================

#define SHELL_VERSION "0.8.4"

char	cmdline[1];

char    tmpstr[256];

char		cur_dir[FILENAME_MAX];

/// ===========================================================

char		*ALIASES = NULL;
unsigned	ALIAS_NUM = 0;

/// ===========================================================

#define CMD_HISTORY_NUM 11

char		CMD[FILENAME_MAX * 2];
char		CMD_HISTORY[CMD_HISTORY_NUM][FILENAME_MAX * 2];
char		CMD_NUM = 0;
char		CMD_HISTORY_NUM_REAL = 0;
unsigned 	LAST_PID = 0;

/// ===========================================================

const char script_sign[] = "#SHS";

/// ===========================================================


#endif // SHELL_GLOBALS_H
