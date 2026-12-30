/* Fig 8.31: time the execution of each argument */
#include "apue.h"
#include <sys/times.h>
int main(int argc, char *argv[])
{
    long tick = sysconf(_SC_CLK_TCK);
    for (int i = 1; i < argc; i++) {
        struct tms a, b;
        printf("\ncommand: %s\n", argv[i]);
        fflush(stdout);
        clock_t start = times(&a);
        int status = apue_system(argv[i]);
        clock_t stop = times(&b);
        if (start == -1 || stop == -1 || status < 0)
            err_sys("error");
        printf("  real:  %7.2f\n  user:  %7.2f\n  sys:   %7.2f\n", (stop - start) / (double)tick,
               (b.tms_utime - a.tms_utime) / (double)tick, (b.tms_stime - a.tms_stime) / (double)tick);
        printf("  child user:  %7.2f\n  child sys:   %7.2f\n",
               (b.tms_cutime - a.tms_cutime) / (double)tick, (b.tms_cstime - a.tms_cstime) / (double)tick);
        pr_exit(status);
    }
    return 0;
}
