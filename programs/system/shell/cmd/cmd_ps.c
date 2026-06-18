#include <string.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../funcs.h"

int cmd_ps(char param[])
{
	int i, n, sel;
	ksys_thread_t buf1k;
	unsigned PID;
	short STATE;

	sel = param && strlen(param) > 0;

	printf("      PID        NAME RAM KB\n\r");

	for (i = 1;; i++) {
		n = _ksys_thread_info(&buf1k, i);
		PID = buf1k.pid;
		STATE = buf1k.slot_state;
		if (9 != STATE) {
			if (!sel || 0 == strnicmp(param, buf1k.name, 10)) {
				printf("  %7u %11s %d\n\r", PID, buf1k.name, (*(int *)(buf1k.memused) + 1) / 1024);
				if (sel) {
					LAST_PID = PID;
					int cpu_tck = _ksys_get_cpu_clock() / 100;
					printf("  CPU %d%% RAM %d\n\r", buf1k.cpu_usage / cpu_tck, *(int *)(buf1k.memused) + 1);
				}
			}
		}
		if (i == n)
			break;
	}

	return true;
}
