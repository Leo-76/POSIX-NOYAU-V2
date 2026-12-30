/* signal, termios, sys/mman, sys/socket, sys/wait and poll. */
#include "px_mman.h"
#include "px_poll.h"
#include "px_signal.h"
#include "px_socket.h"
#include "px_termios.h"
#include "px_wait.h"
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s (errno %d)\n", __FILE__, __LINE__, #cond, errno); \
} while (0)

static volatile sig_atomic_t seen;

static void handler(int sig) { seen = sig; }

static void test_signals(void)
{
    sigset_t a, b, pending;

    px_sigemptyset(&a);
    sigemptyset(&b);
    for (int s = 1; s <= 31; s += 3) {
        px_sigaddset(&a, s);
        sigaddset(&b, s);
    }
    for (int s = 1; s <= 64; s++)
        CHECK(px_sigismember(&a, s) == sigismember(&b, s));
    px_sigdelset(&a, 1);
    CHECK(!px_sigismember(&a, 1) && px_sigaddset(&a, 0) == -1 && errno == EINVAL);

    CHECK(px_signal(SIGUSR1, handler) == SIG_DFL);
    CHECK(px_raise(SIGUSR1) == 0 && seen == SIGUSR1);
    struct sigaction old;
    CHECK(px_sigaction(SIGUSR1, NULL, &old) == 0 && old.sa_handler == handler);

    sigset_t block, before;
    int got = 0;
    px_sigemptyset(&block);
    px_sigaddset(&block, SIGUSR2);
    CHECK(px_sigprocmask(SIG_BLOCK, &block, &before) == 0);
    CHECK(px_kill(getpid(), SIGUSR2) == 0);
    CHECK(px_sigpending(&pending) == 0 && px_sigismember(&pending, SIGUSR2) == 1);
    CHECK(px_sigwait(&block, &got) == 0 && got == SIGUSR2);
    siginfo_t info;
    CHECK(px_sigqueue(getpid(), SIGUSR2, (union sigval){.sival_int = 42}) == 0);
    CHECK(px_sigwaitinfo(&block, &info) == SIGUSR2 && info.si_value.sival_int == 42);
    struct timespec none = {0, 0};
    CHECK(px_sigtimedwait(&block, &info, &none) == -1 && errno == EAGAIN);
    CHECK(px_pthread_sigmask(SIG_SETMASK, &before, NULL) == 0);

    char name[32];
    int number;
    for (int s = 1; s <= SIGRTMAX; s++)
        if (px_sig2str(s, name) == 0)
            CHECK(px_str2sig(name, &number) == 0 && number == s);
    CHECK(px_str2sig("NOPE", &number) == -1);
}

static void test_wait(void)
{
    int status;
    pid_t pid = fork();

    if (pid == 0)
        _exit(6);
    CHECK(px_waitpid(pid, &status, 0) == pid && WEXITSTATUS(status) == 6);
    CHECK(px_wait(&status) == -1 && errno == ECHILD);
    pid = fork();
    if (pid == 0)
        _exit(8);
    siginfo_t info;
    CHECK(px_waitid(P_PID, (id_t)pid, &info, WEXITED) == 0 && info.si_status == 8);
}

static void test_sockets(void)
{
    int fd[2];
    char buf[16] = {0};

    CHECK(px_socketpair(AF_UNIX, SOCK_STREAM, 0, fd) == 0);
    struct pollfd p = {.fd = fd[1], .events = POLLIN};
    CHECK(px_poll(&p, 1, 0) == 0);
    CHECK(px_send(fd[0], "ping", 4, 0) == 4);
    CHECK(px_poll(&p, 1, -1) == 1 && (p.revents & POLLIN));
    CHECK(px_recv(fd[1], buf, sizeof buf, 0) == 4 && memcmp(buf, "ping", 4) == 0);
    CHECK(px_sockatmark(fd[0]) >= 0 || errno == EOPNOTSUPP || errno == ENOTTY || errno == EINVAL);
    CHECK(px_shutdown(fd[0], SHUT_WR) == 0 && px_recv(fd[1], buf, 1, 0) == 0);
    close(fd[0]);
    close(fd[1]);

    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t len = sizeof addr;
    int server = px_socket(AF_INET, SOCK_STREAM, 0), one = 1;
    CHECK(server >= 0 && px_setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one) == 0);
    CHECK(px_bind(server, (struct sockaddr *)&addr, len) == 0 && px_listen(server, 1) == 0);
    CHECK(px_getsockname(server, (struct sockaddr *)&addr, &len) == 0 && addr.sin_port != 0);
    int client = px_socket(AF_INET, SOCK_STREAM, 0);
    CHECK(px_connect(client, (struct sockaddr *)&addr, len) == 0);
    int peer = px_accept(server, NULL, NULL);
    CHECK(peer >= 0 && px_getpeername(client, (struct sockaddr *)&addr, &len) == 0);
    CHECK(px_send(client, "tcp", 3, 0) == 3 && px_recv(peer, buf, 3, MSG_WAITALL) == 3);
    int type = 0;
    socklen_t tlen = sizeof type;
    CHECK(px_getsockopt(peer, SOL_SOCKET, SO_TYPE, &type, &tlen) == 0 && type == SOCK_STREAM);
    close(peer);
    close(client);
    close(server);
}

static void test_memory(void)
{
    long page = sysconf(_SC_PAGESIZE);
    char *m = px_mmap(NULL, page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    CHECK(m != MAP_FAILED);
    m[0] = 'x';
    CHECK(px_posix_madvise(m, page, POSIX_MADV_DONTNEED) == 0 && m[0] == 'x');
    CHECK(px_posix_madvise(m, page, 99) == EINVAL);
    CHECK(px_mprotect(m, page, PROT_READ) == 0 && px_msync(m, page, MS_SYNC) == 0);
    CHECK(px_mlock(m, page) == 0 && px_munlock(m, page) == 0 && px_munlockall() == 0);
    CHECK(px_munmap(m, page) == 0);

    char name[64];
    snprintf(name, sizeof name, "/px-test-%ld", (long)getpid());
    int fd = px_shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600);
    CHECK(fd >= 0);
    close(fd);
    CHECK(px_shm_unlink(name) == 0 && px_shm_unlink(name) == -1 && errno == ENOENT);
}

static void test_terminal(void)
{
    int master = posix_openpt(O_RDWR | O_NOCTTY);

    CHECK(master >= 0 && grantpt(master) == 0 && unlockpt(master) == 0);
    int fd = open(ptsname(master), O_RDWR | O_NOCTTY);
    CHECK(fd >= 0);
    struct termios a, b;
    CHECK(px_tcgetattr(fd, &a) == 0 && tcgetattr(fd, &b) == 0);
    CHECK(a.c_iflag == b.c_iflag && a.c_lflag == b.c_lflag && a.c_cc[VMIN] == b.c_cc[VMIN]);
    a.c_lflag &= ~(tcflag_t)ECHO;
    CHECK(px_cfsetospeed(&a, B9600) == 0 && px_cfsetispeed(&a, B9600) == 0);
    CHECK(px_tcsetattr(fd, TCSANOW, &a) == 0 && tcgetattr(fd, &b) == 0);
    CHECK(!(b.c_lflag & ECHO) && cfgetospeed(&b) == B9600 && px_cfgetispeed(&a) == B9600);
    struct winsize w = {.ws_row = 33, .ws_col = 101}, r;
    CHECK(px_tcsetwinsize(fd, &w) == 0 && px_tcgetwinsize(fd, &r) == 0 && r.ws_col == 101);
    CHECK(px_tcflush(fd, TCIOFLUSH) == 0 && px_tcdrain(fd) == 0 && px_tcflow(fd, TCOON) == 0);
    CHECK(px_tcsendbreak(fd, 0) == 0);
    CHECK(px_tcgetattr(-1, &a) == -1 && errno == EBADF);
    close(fd);
    close(master);
}

int main(void)
{
    test_signals();
    test_wait();
    test_sockets();
    test_memory();
    test_terminal();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
