/* Fig 8.16: execle and execlp with echoall */
#include "apue.h"
#include <libgen.h>
int main(int argc, char *argv[])
{
    static char *env_init[] = { "USER=unknown", "PATH=/tmp", NULL };
    char path[PATH_MAX], self[PATH_MAX];
    snprintf(self, sizeof self, "%s", argv[0]);
    char *dir = dirname(self);
    snprintf(path, sizeof path, "%.4000s/echoall", dir);
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        execle(path, "echoall", "myarg1", "MY ARG2", (char *)0, env_init);
        err_sys("execle error");
    }
    if (waitpid(pid, NULL, 0) < 0)
        err_sys("wait error");
    setenv("PATH", dir, 1);
    if ((pid = fork()) < 0)
        err_sys("fork error");
    if (pid == 0) {
        execlp("echoall", "echoall", "only 1 arg", (char *)0);
        err_sys("execlp error");
    }
    waitpid(pid, NULL, 0);
    return 0;
}
