#ifndef SHELL_CMD_H
#define SHELL_CMD_H

#include "../types.h"

int cmd_about(char arg[]);
int cmd_alias(char arg[]);
int cmd_cd(char dir[]);
int cmd_clear(char arg[]);
int cmd_date(char arg[]);
int cmd_echo(char text[]);
int cmd_exit(char arg[]);
int cmd_memory(char arg[]);
int cmd_help(char cmd[]);
int cmd_kill(char process[]);
int cmd_pkill(char process_name[]);
int cmd_ls(char dir[]);
int cmd_lsmod(char param[]);
int cmd_mkdir(char dir[]);
int cmd_more(char file[]);
int cmd_ps(char arg[]);
int cmd_pwd(char arg[]);
int cmd_reboot(char arg[]);
int cmd_rm(char file[]);
int cmd_rmdir(char dir[]);
int cmd_touch(char file[]);
int cmd_ver(char arg[]);
int cmd_sleep(char arg[]);
int cmd_shutdown(char arg[]);
int cmd_uptime(char param[]);
// int cmd_killall(char process_name[]);
int cmd_history(char arg[]);
int cmd_kfetch(char param[]);
int cmd_cp(char param[]);
int cmd_mv(char param[]);
int cmd_ren(char param[]);
int cmd_waitfor(char param[]);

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
#undef ADD_COMMAND

const int NUM_OF_CMD = sizeof(COMMANDS) / sizeof(COMMANDS[0]);

#endif