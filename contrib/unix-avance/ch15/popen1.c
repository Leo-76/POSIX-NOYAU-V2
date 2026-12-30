/* Fig 15.15: run input through the lowercasing filter */
#include "apue.h"
#include <libgen.h>
int main(int argc, char *argv[])
{
    char self[PATH_MAX], cmd[PATH_MAX + 16], line[MAXLINE];
    snprintf(self, sizeof self, "%s", argv[0]);
    snprintf(cmd, sizeof cmd, "'%s/myuclc'", dirname(self));
    FILE *in = apue_popen(cmd, "r");
    if (in == NULL)
        err_sys("popen error");
    for (;;) {
        fputs("prompt> ", stdout);
        fflush(stdout);
        if (fgets(line, MAXLINE, in) == NULL)
            break;
        if (fputs(line, stdout) == EOF)
            err_sys("fputs error to pipe");
    }
    if (apue_pclose(in) == -1)
        err_sys("pclose error");
    putchar('\n');
    return 0;
}
