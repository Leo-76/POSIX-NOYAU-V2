/* Fig 10.25: abort still terminates when the handler returns */
#include "apue.h"
static void on_abrt(int signo)
{
    ssize_t r = write(1, "handler\n", 8);
    (void)r;
}
int main(void)
{
    signal(SIGABRT, on_abrt);
    apue_abort();
}
