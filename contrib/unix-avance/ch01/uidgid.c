/* Fig 1.9: print user and group IDs */
#include "apue.h"
int main(void)
{
    printf("uid = %d, gid = %d\n", (int)getuid(), (int)getgid());
    return 0;
}
