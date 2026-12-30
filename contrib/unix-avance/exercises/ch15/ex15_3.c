/* Ex. 15.3: popen of a command that does not exist */
#include "apue.h"
int main(void)
{
    char line[MAXLINE];
    FILE *fp = apue_popen("no-such-command 2>/dev/null", "r");
    if (fp == NULL) err_sys("popen");
    printf("popen succeeded; output: %s\n", fgets(line, sizeof line, fp) ? line : "(none)");
    fflush(stdout);
    pr_exit(apue_pclose(fp));
    return 0;
}
