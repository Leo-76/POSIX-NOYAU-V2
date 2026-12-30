/* Fig 10.5: what NOT to do: a non-reentrant call inside a handler */
#include "apue.h"
/* The handler calls getpwnam(); results may be corrupted or the program may
 * hang. Bounded to a few seconds so that it can be run safely. */
#include <pwd.h>
static volatile sig_atomic_t alarms;
static void on_alarm(int signo)
{
    getpwnam("root");
    if (++alarms < 3)
        alarm(1);
}
int main(void)
{
    signal_restart(SIGALRM, on_alarm);
    alarm(1);
    while (alarms < 3) {
        struct passwd *p = getpwnam("nobody");
        if (p == NULL)
            break;
        if (strcmp(p->pw_name, "nobody") != 0)
            printf("return value corrupted: %s\n", p->pw_name);
    }
    puts("done");
    return 0;
}
