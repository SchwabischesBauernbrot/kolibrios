#include "cmd.h"

#define ADD_COMMAND(cmd) {.name = #cmd + (sizeof("cmd_") - 1), .handler = (void *)&cmd}
const command_t COMMANDS[] = {
    ADD_COMMAND(cmd_about),
    ADD_COMMAND(cmd_alias),
    ADD_COMMAND(cmd_cd),
    ADD_COMMAND(cmd_clear),
    ADD_COMMAND(cmd_date),
    ADD_COMMAND(cmd_echo),
    ADD_COMMAND(cmd_exit),
    ADD_COMMAND(cmd_memory),
    ADD_COMMAND(cmd_help),
    ADD_COMMAND(cmd_kill),
    ADD_COMMAND(cmd_pkill),
    ADD_COMMAND(cmd_ls),
    ADD_COMMAND(cmd_lsmod),
    ADD_COMMAND(cmd_mkdir),
    ADD_COMMAND(cmd_more),
    ADD_COMMAND(cmd_ps),
    ADD_COMMAND(cmd_pwd),
    ADD_COMMAND(cmd_reboot),
    ADD_COMMAND(cmd_rm),
    ADD_COMMAND(cmd_rmdir),
    ADD_COMMAND(cmd_touch),
    ADD_COMMAND(cmd_ver),
    ADD_COMMAND(cmd_sleep),
    ADD_COMMAND(cmd_shutdown),
    ADD_COMMAND(cmd_uptime),
    // ADD_COMMAND(cmd_killall),
    ADD_COMMAND(cmd_history),
    ADD_COMMAND(cmd_kfetch),
    ADD_COMMAND(cmd_cp),
    ADD_COMMAND(cmd_mv),
    ADD_COMMAND(cmd_ren),
    ADD_COMMAND(cmd_waitfor)};

const int NUM_OF_CMD = sizeof(COMMANDS) / sizeof(COMMANDS[0]);
