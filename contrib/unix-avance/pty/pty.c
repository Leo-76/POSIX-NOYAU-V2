/*
 * Run a program on a new pseudo terminal (19.11, 19.12, 19.16).
 *   pty [-d driver] [-einv] program [args...]
 *   -d  let "driver" generate the input and read the output
 *   -e  no echo on the slave     -i  ignore end of file on standard input
 *   -n  not interactive          -v  verbose
 */
#include "apue.h"

static void set_noecho(int fd)
{
    struct termios t;
    if (tcgetattr(fd, &t) < 0)
        err_sys("tcgetattr error");
    t.c_lflag &= ~(ECHO | ECHOE | ECHOK | ECHONL);
    t.c_oflag &= ~ONLCR;
    if (tcsetattr(fd, TCSANOW, &t) < 0)
        err_sys("tcsetattr error");
}

static volatile sig_atomic_t got_term;
static void on_term(int signo) { got_term = 1; }

/* parent copies stdin to the master, child copies the master to stdout */
static void loop(int ptym, int ignore_eof)
{
    char buf[512];
    ssize_t n;
    pid_t child = fork();
    if (child < 0)
        err_sys("fork error");
    if (child == 0) {
        for (;;) {
            if ((n = read(STDIN_FILENO, buf, sizeof buf)) < 0)
                err_sys("read error from stdin");
            if (n == 0)
                break;
            if (writen(ptym, buf, n) != n)
                err_sys("writen error to master pty");
        }
        if (!ignore_eof)
            kill(getppid(), SIGTERM);
        exit(0);
    }
    if (signal_intr(SIGTERM, on_term) == SIG_ERR)
        err_sys("signal error for SIGTERM");
    for (;;) {
        if ((n = read(ptym, buf, sizeof buf)) <= 0)
            break;                  /* end of file, EIO or our SIGTERM */
        if (writen(STDOUT_FILENO, buf, n) != n)
            err_sys("writen error to stdout");
    }
    if (got_term == 0)
        kill(child, SIGTERM);
}

/* replace our stdin and stdout with a stream pipe to the driver program */
static void do_driver(const char *driver)
{
    int pipefd[2];
    if (fd_pipe(pipefd) < 0)
        err_sys("can't create stream pipe");
    pid_t child = fork();
    if (child < 0)
        err_sys("fork error");
    if (child == 0) {
        close(pipefd[1]);
        if (dup2(pipefd[0], 0) != 0 || dup2(pipefd[0], 1) != 1)
            err_sys("dup2 error");
        if (pipefd[0] > 2)
            close(pipefd[0]);
        execlp(driver, driver, (char *)0);
        err_sys("execlp error for: %s", driver);
    }
    close(pipefd[0]);
    if (dup2(pipefd[1], 0) != 0 || dup2(pipefd[1], 1) != 1)
        err_sys("dup2 error");
    if (pipefd[1] > 2)
        close(pipefd[1]);
}

int main(int argc, char *argv[])
{
    int c, noecho = 0, ignore_eof = 0, verbose = 0;
    int interactive = isatty(STDIN_FILENO);
    const char *driver = NULL;
    while ((c = getopt(argc, argv, "+d:einv")) != -1)
        switch (c) {
        case 'd': driver = optarg; break;
        case 'e': noecho = 1; break;
        case 'i': ignore_eof = 1; break;
        case 'n': interactive = 0; break;
        case 'v': verbose = 1; break;
        default:  err_quit("usage: pty [-d driver] [-einv] program [arg...]");
        }
    if (optind >= argc)
        err_quit("usage: pty [-d driver] [-einv] program [arg...]");

    struct termios t;
    struct winsize size;
    int fdm;
    char slave[32];
    pid_t pid;
    if (interactive) {              /* copy our terminal's settings */
        if (tcgetattr(STDIN_FILENO, &t) < 0 || ioctl(STDIN_FILENO, TIOCGWINSZ, &size) < 0)
            err_sys("can't read terminal settings");
        pid = pty_fork(&fdm, slave, sizeof slave, &t, &size);
    } else {
        pid = pty_fork(&fdm, slave, sizeof slave, NULL, NULL);
    }
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        if (noecho)
            set_noecho(STDIN_FILENO);
        execvp(argv[optind], &argv[optind]);
        err_sys("can't execute: %s", argv[optind]);
    }
    if (verbose)
        fprintf(stderr, "slave name = %s\ndriver = %s\n", slave, driver ? driver : "(none)");
    if (interactive && driver == NULL) {
        if (tty_raw(STDIN_FILENO) < 0)
            err_sys("tty_raw error");
        if (atexit(tty_atexit) < 0)
            err_sys("atexit error");
    }
    if (driver != NULL)
        do_driver(driver);
    loop(fdm, ignore_eof);
    return 0;
}
