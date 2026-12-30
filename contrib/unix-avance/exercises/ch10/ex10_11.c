/* Ex. 10.11: the file size limit: a short write, then SIGXFSZ */
#include "apue.h"
#include <sys/resource.h>
static void on_xfsz(int s) { ssize_t r = write(2, "caught SIGXFSZ\n", 15); (void)r; }
int main(void)
{
    struct rlimit rl;
    char buf[100];
    ssize_t n;
    if (getrlimit(RLIMIT_FSIZE, &rl) < 0)
        err_sys("getrlimit");
    rl.rlim_cur = 1024;
    if (setrlimit(RLIMIT_FSIZE, &rl) < 0 || signal_intr(SIGXFSZ, on_xfsz) == SIG_ERR)
        err_sys("setup");
    while ((n = read(0, buf, sizeof buf)) > 0) {
        ssize_t w = write(1, buf, n);
        if (w != n) {
            fprintf(stderr, "write returned %zd of %zd\n", w, n);
            if (w < 0)
                err_sys("write");
        }
    }
    return 0;
}
