/* Fig 8.23/8.24: call system() and report the status */
#include "apue.h"
int main(int argc, char *argv[])
{
    const char *def[] = { "date", "nosuchcommand", "who; exit 44" };
    int n = argc > 1 ? argc - 1 : 3;
    for (int i = 0; i < n; i++) {
        int status = apue_system(argc > 1 ? argv[i + 1] : def[i]);
        if (status < 0)
            err_sys("system() error");
        pr_exit(status);
        fflush(stdout);
    }
    return 0;
}
