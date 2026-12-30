/* Fig 15.5: send data from parent to child through a pipe */
#include "apue.h"
int main(void)
{
    int fd[2];
    char line[MAXLINE];
    if (pipe(fd) < 0)
        err_sys("pipe error");
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid > 0) {
        close(fd[0]);
        writen(fd[1], "hello world\n", 12);
        close(fd[1]);
        waitpid(pid, NULL, 0);
    } else {
        close(fd[1]);
        ssize_t n = read(fd[0], line, MAXLINE);
        writen(STDOUT_FILENO, line, n > 0 ? n : 0);
    }
    return 0;
}
