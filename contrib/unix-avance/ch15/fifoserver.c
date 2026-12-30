/* Fig 15.22/15.23: clients talk to a server through FIFOs */
#include "apue.h"
/* fifoserver serve <fifo> [count]  |  fifoserver ask <fifo> <text> */
struct request { pid_t pid; char text[200]; };      /* < PIPE_BUF: atomic */

static void reply_name(char *out, size_t n, const char *base, pid_t pid)
{
    snprintf(out, n, "%s.%ld", base, (long)pid);
}
int main(int argc, char *argv[])
{
    if (argc < 3)
        err_quit("usage: fifoserver serve|ask fifo [...]");
    char name[PATH_MAX];
    struct request req;
    signal_restart(SIGPIPE, SIG_IGN);
    if (strcmp(argv[1], "serve") == 0) {
        int left = argc > 3 ? atoi(argv[3]) : -1;
        if (mkfifo(argv[2], FILE_MODE) < 0 && errno != EEXIST)
            err_sys("mkfifo error");
        int rd = open(argv[2], O_RDWR);     /* never see end of file */
        if (rd < 0)
            err_sys("open error");
        while (left != 0 && readn(rd, &req, sizeof req) == sizeof req) {
            req.text[sizeof req.text - 1] = 0;
            reply_name(name, sizeof name, argv[2], req.pid);
            int wr = open(name, O_WRONLY | O_NONBLOCK);
            if (wr < 0) {
                err_ret("client %ld is gone", (long)req.pid);
                continue;
            }
            char out[256];
            int n = snprintf(out, sizeof out, "server got: %s\n", req.text);
            writen(wr, out, n);
            close(wr);
            left--;
        }
        unlink(argv[2]);
    } else {
        memset(&req, 0, sizeof req);
        req.pid = getpid();
        snprintf(req.text, sizeof req.text, "%s", argc > 3 ? argv[3] : "");
        reply_name(name, sizeof name, argv[2], req.pid);
        if (mkfifo(name, S_IRUSR | S_IWUSR) < 0)
            err_sys("mkfifo error");
        int rd = open(name, O_RDONLY | O_NONBLOCK);
        int wr = open(argv[2], O_WRONLY);
        if (rd < 0 || wr < 0 || writen(wr, &req, sizeof req) != sizeof req) {
            unlink(name);
            err_sys("can't reach the server");
        }
        int hold = open(name, O_WRONLY);    /* block until data, not EOF */
        clr_fl(rd, O_NONBLOCK);
        char buf[256];
        ssize_t n = read(rd, buf, sizeof buf);
        if (n > 0)
            writen(1, buf, n);
        close(hold);
        unlink(name);
    }
    return 0;
}
