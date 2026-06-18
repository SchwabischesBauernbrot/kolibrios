#ifndef SHELL_GLOBALS_H
#define SHELL_GLOBALS_H

#include <stdio.h>

/// ===========================================================

#include "locale/locale.h"
#include "cmd/cmd.h"

/// ===========================================================

#define SHELL_VERSION "0.9.0"

#define script_sign "#SHS"

#define CMD_HISTORY_NUM 11

/// ===========================================================

extern char cmdline[256];
extern char cur_dir[FILENAME_MAX];

/// ===========================================================

extern char *ALIASES;
extern unsigned ALIAS_NUM;

/// ===========================================================

extern char CMD[FILENAME_MAX * 2];
extern char CMD_HISTORY[CMD_HISTORY_NUM][FILENAME_MAX * 2];
extern char CMD_NUM;
extern char CMD_HISTORY_NUM_REAL;
extern unsigned LAST_PID;

/// ===========================================================

#endif // SHELL_GLOBALS_H
