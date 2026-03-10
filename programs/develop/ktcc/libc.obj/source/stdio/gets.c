#include <stdio.h>
#include <string.h>
#include "conio.h"
#include <errno.h>
#include <limits.h>

char *gets_s(char* str, size_t n)
{
    con_init();
    if(con_gets(str, n)==NULL){
        errno = EIO;
        return NULL;
    }
    
    int str_len = strlen(str);
    if(str[str_len-1]=='\n'){
        str[str_len-1]='\0';
    }
    return str;
}
