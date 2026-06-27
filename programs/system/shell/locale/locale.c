#include <sys/ksys.h>
#include "eng/globals.h"
#include "rus/globals.h"
#include "locale.h"
#include "../config.h"

const char *CMD_ABOUT_MSG = "Shell" SHELL_VERSION;

char *CMD_HELP;
char *CMD_CD_USAGE;
char *CMD_CP_USAGE;
char *CMD_DATE_DATE_FMT;
char *CMD_DATE_DATE_FMT;
char *CMD_DATE_TIME_FMT;
char *CMD_FREE_FMT;
char *CMD_HELP_AVAIL;
char *CMD_HELP_CMD_NOT_FOUND;
char *CMD_KILL_USAGE;
char *CMD_MKDIR_USAGE;
char *CMD_MORE_USAGE;
char *CMD_MV_USAGE;
char *CMD_PKILL_HELP;
char *CMD_PKILL_KILL;
char *CMD_PKILL_NOT_KILL;
char *CMD_PKILL_NOT_FOUND;
char *CMD_REN_USAGE;
char *CMD_RM_USAGE;
char *CMD_RMDIR_USAGE;
char *CMD_SLEEP_USAGE;
char *CMD_TOUCH_USAGE;
char *CMD_UPTIME_FMT;
char *CMD_VER_FMT1;
char *CMD_WAITFOR_FMT;
char *EXEC_STARTED_FMT;
char *EXEC_SCRIPT_ERROR_FMT;
char *UNKNOWN_CMD_ERROR;
char *CON_APP_ERROR;
char *FILE_NOT_FOUND_ERROR;
char *ARG_C_REQUIRE_VALUE;

const cmd_help_t* HELPS;

void init_locale()
{
    ksys_lang_t a = _ksys_get_lang();

    if (a == KSYS_LANG_RU)
    {
        set_rus();
    }
    else
    {
        set_eng();
    }
}
