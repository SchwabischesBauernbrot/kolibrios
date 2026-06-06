#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"

int cmd_shutdown(char param[]) {
    _ksys_shutdown(KSYS_SHD_POWEROFF);
    return true;
}

