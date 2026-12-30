/* Fig 4.12: relative and absolute chmod */
#include "apue.h"
int main(void)
{
    struct stat st;
    if (stat("foo", &st) < 0)
        err_sys("stat error for foo");
    if (chmod("foo", (st.st_mode & ~S_IXGRP) | S_ISGID) < 0)
        err_sys("chmod error for foo");
    if (chmod("bar", S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH) < 0)
        err_sys("chmod error for bar");
    return 0;
}
