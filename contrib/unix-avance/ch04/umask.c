/* Fig 4.9: effect of the file mode creation mask */
#include "apue.h"
#define RWALL (S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH)
int main(void)
{
    umask(0);
    if (creat("foo", RWALL) < 0)
        err_sys("creat error for foo");
    umask(S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH);
    if (creat("bar", RWALL) < 0)
        err_sys("creat error for bar");
    return 0;
}
