/* Ex. 7.5: a typedef for exit handlers */
#include "apue.h"
typedef void Exitfunc(void);
static int my_atexit(Exitfunc *f) { return atexit(f); }
static void bye(void) { puts("bye"); }
int main(void)
{
    if (my_atexit(bye) != 0)
        err_quit("atexit");
    return 0;
}
