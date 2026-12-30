/* Fig 6.11: formatting times with strftime */
#include "apue.h"
int main(void)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    char small[16], big[64];
    if (tm == NULL)
        err_sys("localtime error");
    if (strftime(small, sizeof small, "time and date: %r, %a %b %d, %Y", tm) == 0)
        printf("buffer of %zu bytes is too small\n", sizeof small);
    else
        puts(small);
    if (strftime(big, sizeof big, "time and date: %r, %a %b %d, %Y", tm) == 0)
        printf("buffer of %zu bytes is too small\n", sizeof big);
    else
        puts(big);
    return 0;
}
