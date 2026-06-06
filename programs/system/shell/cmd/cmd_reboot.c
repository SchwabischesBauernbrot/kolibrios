#include <string.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"


int cmd_reboot(char param[]) {
	if (!strcmp(param, "kernel"))
		_ksys_shutdown(KSYS_SHD_RESTART_KRN);
	else
		_ksys_shutdown(KSYS_SHD_REBOOT);
	return true;
}

