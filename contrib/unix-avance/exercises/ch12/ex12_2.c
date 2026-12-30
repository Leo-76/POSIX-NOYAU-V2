/* Ex. 12.2: putenv_r, thread-safe and async-signal-safe */
#include "apue.h"
/*
 * No malloc and no stdio: the environment vector is a static array. All
 * signals are blocked while the mutex is held, so a handler cannot re-enter.
 */
#include <pthread.h>
#define MAXENV 1024
extern char **environ;
static char *table[MAXENV + 1];
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

static int putenv_r(char *string)
{
    char *eq = strchr(string, '=');
    if (eq == NULL || eq == string) { errno = EINVAL; return -1; }
    size_t len = (size_t)(eq - string) + 1;
    sigset_t all, old;
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, &old);
    pthread_mutex_lock(&m);
    int rc = 0, n = 0;
    if (environ != table) {
        while (environ[n] != NULL && n < MAXENV) {
            table[n] = environ[n];
            n++;
        }
        if (environ[n] != NULL) rc = -1;
        else { table[n] = NULL; environ = table; }
    }
    if (rc == 0) {
        for (n = 0; table[n] != NULL && strncmp(table[n], string, len) != 0; n++)
            ;
        if (table[n] != NULL)
            table[n] = string;
        else if (n < MAXENV) {
            table[n + 1] = NULL;
            table[n] = string;
        } else
            rc = -1;
    }
    pthread_mutex_unlock(&m);
    pthread_sigmask(SIG_SETMASK, &old, NULL);
    if (rc < 0) errno = ENOMEM;
    return rc;
}
int main(void)
{
    static char a[] = "EX=one", b[] = "EX=two";
    if (putenv_r(a) != 0 || putenv_r(b) != 0)
        err_sys("putenv_r");
    printf("EX = %s\n", getenv("EX"));
    return 0;
}
