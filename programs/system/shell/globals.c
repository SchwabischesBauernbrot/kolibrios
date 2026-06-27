#include "globals.h"

char cur_dir[FILENAME_MAX];

/// ===========================================================

char *ALIASES = NULL;
unsigned ALIAS_NUM = 0;

/// ===========================================================

char CMD[FILENAME_MAX * 2] = "/sys/settings/.shell";
char CMD_HISTORY[CMD_HISTORY_NUM][FILENAME_MAX * 2];
char CMD_NUM = 0;
char CMD_HISTORY_NUM_REAL = 0;
unsigned LAST_PID = 0;

