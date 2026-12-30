/* Fig 15.11: the same with popen */
#include "apue.h"
int main(int argc, char *argv[])
{
    if (argc != 2)
        err_quit("usage: pager2 <pathname>");
    FILE *in = fopen(argv[1], "r");
    if (in == NULL)
        err_sys("can't open %s", argv[1]);
    FILE *out = apue_popen("${PAGER:-more}", "w");
    if (out == NULL)
        err_sys("popen error");
    signal_restart(SIGPIPE, SIG_IGN);
    char line[MAXLINE];
    while (fgets(line, MAXLINE, in) != NULL)
        if (fputs(line, out) == EOF)
            break;
    if (ferror(in))
        err_sys("read error");
    if (apue_pclose(out) == -1)
        err_sys("pclose error");
    return 0;
}
