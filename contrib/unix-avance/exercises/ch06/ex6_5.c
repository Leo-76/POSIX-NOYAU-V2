/* Ex. 6.5: print the time like date(1); try several TZ values */
#include "apue.h"
int main(void)
{
    char buf[128];
    time_t t = time(NULL);
    if (strftime(buf, sizeof buf, "%a %b %e %H:%M:%S %Z %Y", localtime(&t)) == 0)
        err_quit("strftime");
    puts(buf);
    return 0;
}
