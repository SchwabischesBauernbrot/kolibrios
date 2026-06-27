#ifndef GLOBALS_ENG_H
#define GLOBALS_ENG_H

#include "../locale.h"
#include "../../config.h"

const cmd_help_t COMMAND_EN_HELP[] = {
	{.cmd = "about", .str = "Displays information about Shell" ENDL},
	{.cmd = "alias", .str = "Allows the user view the current aliases" ENDL},
	{.cmd = "cd", .str = "Changes current directory. Usage:    cd <directory name>" ENDL},
	{.cmd = "clear", .str = "Clears the screen" ENDL},
	{.cmd = "cp", .str = "Copies file" ENDL},
	{.cmd = "mv", .str = "Moves file" ENDL},
	{.cmd = "ren", .str = "Renames file" ENDL},
	{.cmd = "date", .str = "Returns the current date and time" ENDL},
	{.cmd = "echo", .str = "Echoes the data to the screen. Usage:    echo <data>" ENDL},
	{.cmd = "exit", .str = "Exits from Shell" ENDL},
	{.cmd = "free", .str = "Displays total, free and used memory" ENDL},
	{.cmd = "help", .str = "Gives help on commands. Usage:    help ;it lists all builtins    help <command> ;help on command" ENDL},
	{.cmd = "history", .str = "Lists used commands" ENDL},
	{.cmd = "kfetch", .str = "Prints logo and information about system." ENDL},
	{.cmd = "kill", .str = "Stops a running process. Usage:    kill <PID of process>    kill all" ENDL},
	{.cmd = "pkill", .str = "Kills all processes by name. Usage:    pkill <process_name>" ENDL},
	{.cmd = "ls", .str = "Lists the files in a directory. Usage:    ls ;lists the files in current directory    ls <directory> ;lists the files at specified folder    ls -1 ;lists the files in a single column" ENDL},
	{.cmd = "lsmod", .str = "list working driver " ENDL},
	{.cmd = "mkdir", .str = "Create directory and parent directories as needed. Usage:    mkdir <folder/name>" ENDL},
	{.cmd = "more", .str = "Displays a file data to the screen. Usage:    more <file name>" ENDL},
	{.cmd = "ps", .str = "Lists the current processes running  or shows more info on <procname> and save LASTPID" ENDL},
	{.cmd = "pwd", .str = "Displays the name of the working directory" ENDL},
	{.cmd = "reboot", .str = "Reboots the computer or KolibriOS kernel. Usage:    reboot ;reboot a PC    reboot kernel ;reboot the KolibriOS kernel" ENDL},
	{.cmd = "rm", .str = "Removes a file. Usage:    rm file name>" ENDL},
	{.cmd = "rmdir", .str = "Removes a folder. Usage:    rmdir <directory>" ENDL},
	{.cmd = "shutdown", .str = "Turns off the computer" ENDL},
	{.cmd = "sleep", .str = "Stops the shell for the desired period. Usage:    sleep <time in the 1/100 of second>  Example:    sleep 500 ;pause for 5sec." ENDL},
	{.cmd = "touch", .str = "Creates an empty file or updates the time/date stamp on a file. Usage:    touch <file name>" ENDL},
	{.cmd = "uptime", .str = "Displays the uptime" ENDL},
	{.cmd = "ver", .str = "Displays version. Usage:    ver ;Shell version    ver kernel ;version of KolibriOS kernel    ver cpu ;information about CPU" ENDL},
	{.cmd = "waitfor", .str = "Stops console waiting while process finish. Usage:    waitfor ;waiting previous started executable LASTPID    waitfor <PID>;awaiting PID finish" ENDL},
};

inline void set_eng()
{
	HELPS = COMMAND_EN_HELP;

	CMD_HELP = "Shell version " SHELL_VERSION "\n"
			   "These shell commands are defined internally. Type \'help\' to see this list.\n"
			   "Type \'help name\' to find out more about the function \'name\'.\n";

	CMD_CD_USAGE = "cd <directory>" ENDL;
	CMD_CP_USAGE = "cp <file_in> <file_out>" ENDL;
	CMD_DATE_DATE_FMT = "Date [dd.mm.yy]: %x%x.%x%x.%x%x" ENDL;
	CMD_DATE_TIME_FMT = "Time [hh:mm:ss]: %x%x:%x%x:%x%x" ENDL;
	CMD_FREE_FMT = "Total [kB / MB / %%]:  %-7d / %-5d / 100\n  Free [kB / MB / %%]:  %-7d / %-5d / %d\n  Used [kB / MB / %%]:  %-7d / %-5d / %d" ENDL;
	CMD_HELP_AVAIL = "%d commands available:" ENDL;
	CMD_HELP_CMD_NOT_FOUND = "Command '%s' not found." ENDL;

	CMD_KILL_USAGE = "kill <PID>" ENDL;
	CMD_MKDIR_USAGE = "mkdir <directory>" ENDL;
	CMD_MORE_USAGE = "more <filename>" ENDL;
	CMD_MV_USAGE = "mv <file_in> <file_out>" ENDL;

	CMD_PKILL_HELP = "pkill <process_name>" ENDL;
	CMD_PKILL_KILL = "PID: %u - killed" ENDL;
	CMD_PKILL_NOT_KILL = "PID: %u - not killed" ENDL;
	CMD_PKILL_NOT_FOUND = "No processes with this name were found!" ENDL;

	CMD_REN_USAGE = "ren <file> <new_name>" ENDL;
	CMD_RM_USAGE = "rm <filename>" ENDL;
	CMD_RMDIR_USAGE = "rmdir <directory>" ENDL;
	CMD_SLEEP_USAGE = "sleep <time in the 1/100 of second>" ENDL;
	CMD_TOUCH_USAGE = "touch <filename>" ENDL;
	CMD_UPTIME_FMT = "Uptime: %d day(s), %d:%d:%d.%d" ENDL;
	CMD_VER_FMT1 = "KolibriOS v%u.%u.%u.%u%s%s%s, kernel ABI %u.%u" ENDL;
	CMD_WAITFOR_FMT = "Awaing finish PID %d" ENDL;
	EXEC_STARTED_FMT = "'%s' started. PID = %d" ENDL;
	EXEC_SCRIPT_ERROR_FMT = "Error in '%s' : script must start with #SHS line" ENDL;
	UNKNOWN_CMD_ERROR = "Error!" ENDL;
	CON_APP_ERROR = "Error in console application." ENDL;
	FILE_NOT_FOUND_ERROR = "File '%s' not found." ENDL;
	ARG_C_REQUIRE_VALUE = "Arg -c require a value";
}

#endif // GLOBALS_ENG_H
