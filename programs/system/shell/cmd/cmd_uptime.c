#include <stdio.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"

void get_str_uptime(char *str, const char *fmt, size_t str_len)
{
	unsigned time_tick, up_days, up_hours, up_minutes, up_seconds, up_millisecs;

	time_tick = _ksys_get_tick_count();
	up_days = (time_tick / (24 * 60 * 60 * 100));
	up_hours = (time_tick / (60 * 60 * 100)) % 24;
	up_minutes = (time_tick / (60 * 100)) % 60;
	up_seconds = (time_tick / 100) % 60;
	up_millisecs = (time_tick * 10) % 100;

	snprintf(str, str_len, fmt, up_days, up_hours, up_minutes, up_seconds, up_millisecs);
}

int cmd_uptime(char param[])
{
	char tmpstr[256];
	get_str_uptime(tmpstr, CMD_UPTIME_FMT, sizeof(tmpstr));
	printf(tmpstr);
	return true;
}
