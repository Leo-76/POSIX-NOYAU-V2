/* Ex. 13.4: getlogin after becoming a daemon */
#include "apue.h"
int main(int argc, char *argv[])
{
    char out[PATH_MAX];
    if (argc != 2 || argv[1][0] != '/')
        err_quit("usage: ex13_4 /absolute/output/file");
    snprintf(out, sizeof out, "%s", argv[1]);
    daemonize("ex13_4");
    char *name = getlogin();
    int e = errno;
    FILE *fp = fopen(out, "w");
    if (fp != NULL) {
        fprintf(fp, "getlogin: %s\n", name ? name : strerror(e));
        fclose(fp);
    }
    return 0;
}
