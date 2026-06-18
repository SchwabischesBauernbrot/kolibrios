#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/ksys.h>
#include "../globals.h"

/* waits for LASTPID or pid in param */
int cmd_waitfor(char param[])
{
	int i, n, sel, sel_pid;
	ksys_thread_t buf1k;
	unsigned PID;
	short STATE;

	sel = param && strlen(param) > 0;
	sel_pid = LAST_PID;
	if (sel) {
		sel_pid = atoi(param);
	}
	if (0 == sel_pid)
		return false;

	printf(CMD_WAITFOR_FMT, sel_pid);

	while (1) {
		for (i = 1;; i++)
		{
			n = _ksys_thread_info(&buf1k,i);
			PID = buf1k.pid;
			STATE = buf1k.slot_state;
			if (PID == sel_pid)
				if (9 == STATE)
					goto exit_normal;
				else
					break;
			if (i == n)
				goto exit_normal;
		}
		_ksys_delay(10); // 100ms
	}

exit_normal:
	return true;
}
