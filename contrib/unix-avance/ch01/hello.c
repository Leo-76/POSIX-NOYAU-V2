/* Fig 1.6: print the process ID */
#include "apue.h"
int main(void)
{
    printf("hello world from process ID %ld\n", (long)getpid());
    return 0;
}
