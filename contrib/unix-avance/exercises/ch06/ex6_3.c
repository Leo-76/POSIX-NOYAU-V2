/* Ex. 6.3: every field of utsname */
#include "apue.h"
#include <sys/utsname.h>
int main(void)
{
    struct utsname u;
    if (uname(&u) < 0)
        err_sys("uname");
    printf("sysname:  %s\nnodename: %s\nrelease:  %s\nversion:  %s\nmachine:  %s\ndomain:   %s\n",
           u.sysname, u.nodename, u.release, u.version, u.machine, u.domainname);
    return 0;
}
