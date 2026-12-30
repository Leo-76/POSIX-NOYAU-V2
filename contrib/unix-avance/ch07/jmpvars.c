/* Fig 7.13: which variables keep their value after longjmp */
#include "apue.h"
#include <setjmp.h>
static jmp_buf env;
static int globval;
static void f1(int a, int v, int r, int s)
{
    printf("in f1(): globval = %d, autoval = %d, regival = %d, volaval = %d, statval = %d\n",
           globval, a, r, v, s);
    longjmp(env, 1);
}
int main(void)
{
    int autoval = 2;
    register int regival = 3;
    volatile int volaval = 4;
    static int statval = 5;
    globval = 1;
    if (setjmp(env) != 0) {
        printf("after longjmp: globval = %d, autoval = %d, regival = %d, volaval = %d, statval = %d\n",
               globval, autoval, regival, volaval, statval);
        exit(0);
    }
    globval = 95; autoval = 96; volaval = 97; regival = 98; statval = 99;
    f1(autoval, volaval, regival, statval);
}
