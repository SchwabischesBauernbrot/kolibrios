#include <sys/ksys.h>

int program_run(char cmd[], char param[])
{

	ksys70_t	k70;

	k70.p00 = 7;
	k70.p04 = 0;
	//k70.p08 = (unsigned) param;
	*((unsigned*)&k70 + 2) = (unsigned) param;
	k70.p12 = 0;
	k70.p16 = 0;
	k70.p20 = 0;
	k70.p21 = cmd;

	return _ksys70(&k70).status;
}

