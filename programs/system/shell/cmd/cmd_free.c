#include <stdio.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../locale/locale.h"

int cmd_memory(char param[])
{
	unsigned total, free, used;

	total = _ksys_get_full_ram();
	free = _ksys_get_ram_size();
	used = total - free;

	printf(CMD_FREE_FMT,
		   total, total / 1024, free, free / 1024, (free * 100) / total, used, total / 1024 - free / 1024, 100 - (free * 100) / total);

	return true;
}
