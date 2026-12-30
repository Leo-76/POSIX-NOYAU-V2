/* Fig 15.6: copy a file to the user's pager through a pipe */
#include "apue.h"
int main(int argc, char *argv[])
{
    if (argc != 2)
        err_quit("usage: pager1 <pathname>");
    FILE *fp = fopen(argv[1], "r");
    if (fp == NULL)
        err_sys("can't open %s", argv[1]);
    int fd[2];
    if (pipe(fd) < 0)
        err_sys("pipe error");
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid > 0) {
        close(fd[0]);
        signal_restart(SIGPIPE, SIG_IGN);       /* the pager may quit early */
        char line[MAXLINE];
        while (fgets(line, MAXLINE, fp) != NULL)
            if (writen(fd[1], line, strlen(line)) < 0)
                break;
        close(fd[1]);
        if (waitpid(pid, NULL, 0) < 0)
            err_sys("waitpid error");
    } else {
        close(fd[1]);
        if (fd[0] != STDIN_FILENO) {
            if (dup2(fd[0], STDIN_FILENO) != STDIN_FILENO)
                err_sys("dup2 error");
            close(fd[0]);
        }
        const char *pager = getenv("PAGER") ? getenv("PAGER") : "/bin/more";
        execl("/bin/sh", "sh", "-c", pager, (char *)0);
        err_sys("execl error for %s", pager);
    }
    return 0;
}
