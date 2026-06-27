#ifndef SHELL_LOCALE_H
#define SHELL_LOCALE_H

typedef struct cmd_help
{
    const char* cmd;
    const char *str;
} cmd_help_t;

#define ENDL "\n\r"

extern const char *CMD_ABOUT_MSG;

extern char *CMD_HELP;

extern char *CMD_CD_USAGE;
extern char *CMD_CP_USAGE;
extern char *CMD_DATE_DATE_FMT;
extern char *CMD_DATE_DATE_FMT;
extern char *CMD_DATE_TIME_FMT;
extern char *CMD_FREE_FMT;
extern char *CMD_HELP_AVAIL;
extern char *CMD_HELP_CMD_NOT_FOUND;
extern char *CMD_KILL_USAGE;
extern char *CMD_MKDIR_USAGE;
extern char *CMD_MORE_USAGE;
extern char *CMD_MV_USAGE;
extern char *CMD_PKILL_HELP;
extern char *CMD_PKILL_KILL;
extern char *CMD_PKILL_NOT_KILL;
extern char *CMD_PKILL_NOT_FOUND;
extern char *CMD_REN_USAGE;
extern char *CMD_RM_USAGE;
extern char *CMD_RMDIR_USAGE;
extern char *CMD_SLEEP_USAGE;
extern char *CMD_TOUCH_USAGE;
extern char *CMD_UPTIME_FMT;
extern char *CMD_VER_FMT1;
extern char *CMD_WAITFOR_FMT;
extern char *EXEC_STARTED_FMT;
extern char *EXEC_SCRIPT_ERROR_FMT;
extern char *UNKNOWN_CMD_ERROR;
extern char *CON_APP_ERROR;
extern char *FILE_NOT_FOUND_ERROR;
extern char *ARG_C_REQUIRE_VALUE;

extern const cmd_help_t* HELPS;

void init_locale();

#endif // SHELL_LOCALE_H
