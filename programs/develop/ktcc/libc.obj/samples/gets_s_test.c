#include <stdio.h>

int main()
{
    char buf[10];
    gets_s(buf, sizeof(buf));
    printf("input %s\n", buf);


    gets_s(buf, sizeof(buf));
    printf("input %s\n", buf);


    gets_s(buf, sizeof(buf));
    printf("input %s\n", buf);

    return 0; 
}
