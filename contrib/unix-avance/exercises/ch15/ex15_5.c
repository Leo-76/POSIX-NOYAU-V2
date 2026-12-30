/* Ex. 15.5: the coprocess driver using standard I/O streams */
#include "apue.h"
#include <libgen.h>
int main(int argc, char *argv[])
{
    char self[PATH_MAX], path[PATH_MAX + 16], line[MAXLINE];
    int to[2], from[2];
    snprintf(self, sizeof self, "%s", argv[0]);
    snprintf(path, sizeof path, "%s/add2stdio", dirname(self));
    if (pipe(to) < 0 || pipe(from) < 0) err_sys("pipe");
    pid_t pid = fork();
    if (pid < 0) err_sys("fork");
    if (pid == 0) {
        dup2(to[0], 0);
        dup2(from[1], 1);
        close(to[0]); close(to[1]); close(from[0]); close(from[1]);
        execl(path, path, (char *)0);
        err_sys("execl");
    }
    close(to[0]);
    close(from[1]);
    FILE *out = fdopen(to[1], "w"), *in = fdopen(from[0], "r");
    if (out == NULL || in == NULL || setvbuf(out, NULL, _IOLBF, 0) != 0)
        err_sys("fdopen");
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (fputs(line, out) == EOF) err_sys("write to coprocess");
        if (fgets(line, sizeof line, in) == NULL) break;
        fputs(line, stdout);
    }
    fclose(out);
    fclose(in);
    waitpid(pid, NULL, 0);
    return 0;
}
