#include "apue.h"
#include <sys/resource.h>
#include <sys/select.h>
#include <syslog.h>

static Sigfunc *install(int signo, Sigfunc *func, int restart)
{
    struct sigaction act, old;
    act.sa_handler = func;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    if (restart) {
        act.sa_flags |= SA_RESTART;
    } else {
#ifdef SA_INTERRUPT
        act.sa_flags |= SA_INTERRUPT;
#endif
    }
    if (sigaction(signo, &act, &old) < 0)
        return SIG_ERR;
    return old.sa_handler;
}
/* reliable signal(): SIGALRM is left interrupting so that timeouts work */
Sigfunc *signal_restart(int signo, Sigfunc *f) { return install(signo, f, signo != SIGALRM); }
Sigfunc *signal_intr(int signo, Sigfunc *f) { return install(signo, f, 0); }

void pr_exit(int status)
{
    if (WIFEXITED(status))
        printf("normal termination, exit status = %d\n", WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
        printf("abnormal termination, signal number = %d%s\n", WTERMSIG(status),
               WCOREDUMP(status) ? " (core file generated)" : "");
    else if (WIFSTOPPED(status))
        printf("child stopped, signal number = %d\n", WSTOPSIG(status));
}

/* Print the blocked signals; safe to call from a handler as far as errno goes. */
void pr_mask(const char *str)
{
    int saved = errno;
    sigset_t set;
    if (sigprocmask(0, NULL, &set) < 0) {
        err_ret("sigprocmask error");
    } else {
        printf("%s", str);
        for (int s = 1; s < NSIG; s++) {
            const char *name = sigabbrev_np(s);
            if (name != NULL && sigismember(&set, s) == 1)
                printf(" SIG%s", name);
        }
        printf("\n");
    }
    errno = saved;
}

/* Parent/child rendezvous over two pipes: immune to the signal races. */
static int to_child[2], to_parent[2];

void TELL_WAIT(void)
{
    if (pipe(to_child) < 0 || pipe(to_parent) < 0)
        err_sys("pipe error");
}
static void tell(int fd, char c)
{
    if (write(fd, &c, 1) != 1)
        err_sys("write error");
}
static void await(int fd, char expect)
{
    char c;
    if (read(fd, &c, 1) != 1)
        err_sys("read error");
    if (c != expect)
        err_quit("synchronisation: unexpected byte");
}
void TELL_PARENT(pid_t ppid) { (void)ppid; tell(to_parent[1], 'c'); }
void TELL_CHILD(pid_t pid)   { (void)pid; tell(to_child[1], 'p'); }
void WAIT_PARENT(void)       { await(to_child[0], 'p'); }
void WAIT_CHILD(void)        { await(to_parent[0], 'c'); }

void daemonize(const char *cmd)
{
    struct rlimit rl;
    pid_t pid;

    umask(0);
    if (getrlimit(RLIMIT_NOFILE, &rl) < 0)
        err_quit("%s: can't get file limit", cmd);
    if ((pid = fork()) < 0)
        err_sys("%s: can't fork", cmd);
    else if (pid != 0)
        _exit(0);
    setsid();
    signal_restart(SIGHUP, SIG_IGN);
    if ((pid = fork()) < 0)          /* never reacquire a controlling tty */
        err_sys("%s: can't fork", cmd);
    else if (pid != 0)
        _exit(0);
    if (chdir("/") < 0)
        err_sys("%s: can't change directory to /", cmd);
    rlim_t max = rl.rlim_max == RLIM_INFINITY || rl.rlim_max > 65536 ? 65536 : rl.rlim_max;
    for (rlim_t i = 0; i < max; i++)
        close((int)i);
    int fd0 = open("/dev/null", O_RDWR), fd1 = dup(0), fd2 = dup(0);
    openlog(cmd, LOG_CONS, LOG_DAEMON);
    if (fd0 != 0 || fd1 != 1 || fd2 != 2) {
        syslog(LOG_ERR, "unexpected file descriptors %d %d %d", fd0, fd1, fd2);
        exit(1);
    }
}

void sleep_us(unsigned int usec)
{
    struct timeval tv = { .tv_sec = usec / 1000000, .tv_usec = usec % 1000000 };
    select(0, NULL, NULL, NULL, &tv);
}
