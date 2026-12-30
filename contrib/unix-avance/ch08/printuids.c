/* Fig 8.25: print real and effective user IDs */
#include "apue.h"
int main(void)
{
    printf("real uid = %d, effective uid = %d\n", (int)getuid(), (int)geteuid());
    return 0;
}
