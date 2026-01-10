/* Copyright (C) 2021 Logaev Maxim (turbocat2001), GPLv2 */

#include <sys/ksys.h>

void exit(int status)
{
    __run_atexit();

    // fflush & delete tmp files

    _exit(status);
}
