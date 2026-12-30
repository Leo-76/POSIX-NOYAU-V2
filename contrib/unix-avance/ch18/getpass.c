/* Fig 18.17/18.18: read a password without echo from /dev/tty */
#include "apue.h"
#define MAX_PASS 128
static char *my_getpass(const char *prompt)
{
    static char buf[MAX_PASS + 1];
    char ctty[L_ctermid];
    FILE *fp = fopen(ctermid(ctty), "r+");
    if (fp == NULL)
        return NULL;
    setbuf(fp, NULL);
    sigset_t block, omask;
    sigemptyset(&block);
    sigaddset(&block, SIGINT);
    sigaddset(&block, SIGTSTP);
    sigprocmask(SIG_BLOCK, &block, &omask);
    struct termios old, quiet;
    tcgetattr(fileno(fp), &old);
    quiet = old;
    quiet.c_lflag &= ~(ECHO | ECHOE | ECHOK | ECHONL);
    tcsetattr(fileno(fp), TCSAFLUSH, &quiet);
    fputs(prompt, fp);
    int c, n = 0;
    while ((c = getc(fp)) != EOF && c != '\n')
        if (n < MAX_PASS)
            buf[n++] = (char)c;
    buf[n] = 0;
    putc('\n', fp);
    tcsetattr(fileno(fp), TCSAFLUSH, &old);
    sigprocmask(SIG_SETMASK, &omask, NULL);
    fclose(fp);
    return buf;
}
int main(void)
{
    char *p = my_getpass("Enter password:");
    if (p == NULL)
        err_sys("getpass error");
    printf("read %zu characters\n", strlen(p));
    explicit_bzero(p, strlen(p));       /* never keep it in memory */
    return 0;
}
