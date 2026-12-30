/* Fig 7.3: exit handlers run in reverse order of registration */
#include "apue.h"
static void exit1(void) { printf("first exit handler\n"); }
static void exit2(void) { printf("second exit handler\n"); }
int main(void)
{
    if (atexit(exit2) != 0 || atexit(exit1) != 0 || atexit(exit1) != 0)
        err_sys("can't register exit handler");
    printf("main is done\n");
    return 0;
}
