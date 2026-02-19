#include <stdlib.h>
#include <stdio.h>

#define EXIT_CODE_FORMAT "Exit Code: %d\n"

int main()
{
    printf(EXIT_CODE_FORMAT, system("ls"));
    printf(EXIT_CODE_FORMAT, system("/sys/sysmon"));

    return 0;
}