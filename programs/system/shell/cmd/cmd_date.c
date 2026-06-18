#include <sys/ksys.h>
#include <stdio.h>
#include <stdbool.h>
#include "../locale/locale.h"

int cmd_date(char param[])
{
	ksys_date_t date;
	ksys_time_t time;

	// Получаем упакованную дату
	date = _ksys_get_date();
	printf(CMD_DATE_DATE_FMT,
		   (date.day >> 4), (date.day & 0x0F),	   // day
		   (date.month >> 4), (date.month & 0x0F), // month
		   (date.year >> 4), (date.year & 0x0F)	   // year
	);

	// Получаем упакованное время
	time = _ksys_get_time();
	printf(CMD_DATE_TIME_FMT,
		   (time.hour >> 4), (time.hour & 0x0F), // hours
		   (time.min >> 4), (time.min & 0x0F),	 // minutes
		   (time.sec >> 4), (time.sec & 0x0F)	 // seconds
	);

	return true;
}
