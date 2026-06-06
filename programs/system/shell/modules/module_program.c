#include <sys/ksys.h>

int program_run(char cmd[], char param[])
{
	return _ksys_exec(cmd, param);
}

