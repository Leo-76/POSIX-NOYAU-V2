/*
 * Open server, version 2: a daemon on a UNIX domain socket serving many clients
 * (17.25-17.31). Each file is opened with the client's permissions.
 *   opend2 [-d] [-p] [-s socket]     -d stay in foreground, -p use poll
 */
#include "opend.h"
#include <grp.h>
#include <poll.h>
#include <pwd.h>
#include <sys/fsuid.h>
#include <sys/select.h>
#include <syslog.h>

struct client { int fd; uid_t uid; };

static struct client *clients;
static int nclients;

static int client_add(int fd, uid_t uid)
{
    int i = 0;
    while (i < nclients && clients[i].fd >= 0)
        i++;
    if (i == nclients) {
        int more = nclients + 8;
        struct client *p = realloc(clients, more * sizeof *p);
        if (p == NULL)
            log_sys("realloc error for client array");
        clients = p;
        while (nclients < more)
            clients[nclients++].fd = -1;
    }
    clients[i] = (struct client){ fd, uid };
    return i;
}

static void client_del(int fd)
{
    for (int i = 0; i < nclients; i++)
        if (clients[i].fd == fd) {
            clients[i].fd = -1;
            return;
        }
    log_quit("can't find client entry for fd %d", fd);
}

static const char *pathname;
static int oflag;
static char errmsg[MAXLINE];

static int cli_args(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[0], CL_OPEN) != 0) {
        snprintf(errmsg, sizeof errmsg, "usage: <pathname> <oflag>\n");
        return -1;
    }
    pathname = argv[1];
    oflag = atoi(argv[2]);
    return 0;
}

/* open as the client: switch filesystem identity, including groups, if root */
static int open_as(uid_t uid)
{
    if (geteuid() != 0) {
        if (uid != geteuid()) {
            errno = EPERM;
            return -1;
        }
        return open(pathname, oflag & ~O_CREAT);
    }
    struct passwd *pw = getpwuid(uid);
    if (pw == NULL || initgroups(pw->pw_name, pw->pw_gid) < 0) {
        errno = EPERM;
        return -1;
    }
    setfsgid(pw->pw_gid);
    setfsuid(uid);
    int fd = open(pathname, oflag & ~O_CREAT);
    int e = errno;
    setfsuid(0);
    setfsgid(0);
    setgroups(0, NULL);
    errno = e;
    return fd;
}

static void request(char *buf, ssize_t n, int clifd, uid_t uid)
{
    if (buf[n - 1] != 0) {
        snprintf(errmsg, sizeof errmsg, "request from uid %d not null terminated\n", (int)uid);
        send_err(clifd, -1, errmsg);
        return;
    }
    if (buf_args(buf, cli_args) < 0) {
        send_err(clifd, -1, errmsg);
        return;
    }
    int newfd = open_as(uid);
    if (newfd < 0) {
        snprintf(errmsg, sizeof errmsg, "can't open %.1024s: %s\n", pathname, strerror(errno));
        send_err(clifd, -1, errmsg);
        return;
    }
    if (send_fd(clifd, newfd) < 0)
        log_ret("send_fd error");
    close(newfd);
}

static void on_client(int i)
{
    char buf[MAXLINE];
    int fd = clients[i].fd;
    ssize_t n = read(fd, buf, sizeof buf);
    if (n <= 0) {
        if (n < 0)
            log_ret("read error on fd %d", fd);
        client_del(fd);
        close(fd);
    } else {
        request(buf, n, fd, clients[i].uid);
    }
}

/*
 * Both loops keep their descriptor set up to date as clients come and go
 * instead of rebuilding it before each wait, and stop scanning once every
 * ready descriptor has been handled (exercise 17.5).
 */
static void loop_select(int listenfd)
{
    fd_set all, rset;
    FD_ZERO(&all);
    FD_SET(listenfd, &all);
    int maxfd = listenfd;
    for (;;) {
        rset = all;
        int ready = select(maxfd + 1, &rset, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            log_sys("select error");
        }
        if (FD_ISSET(listenfd, &rset)) {
            ready--;
            uid_t uid;
            int fd = serv_accept(listenfd, &uid);
            if (fd < 0) {
                log_ret("serv_accept error: %d", fd);
            } else if (fd >= FD_SETSIZE) {
                log_msg("too many clients");
                close(fd);
            } else {
                client_add(fd, uid);
                FD_SET(fd, &all);
                if (fd > maxfd)
                    maxfd = fd;
                log_msg("new connection: uid %d, fd %d", (int)uid, fd);
            }
        }
        for (int i = 0; i < nclients && ready > 0; i++) {
            int fd = clients[i].fd;
            if (fd >= 0 && FD_ISSET(fd, &rset)) {
                ready--;
                on_client(i);
                if (clients[i].fd < 0)
                    FD_CLR(fd, &all);
            }
        }
    }
}

static void loop_poll(int listenfd)
{
    int cap = 0;
    struct pollfd *pfd = NULL;
    for (;;) {
        /* slot i + 1 mirrors clients[i]; poll ignores negative descriptors */
        if (cap < nclients + 1) {
            int old = cap;
            cap = nclients + 9;
            pfd = realloc(pfd, cap * sizeof *pfd);
            if (pfd == NULL)
                log_sys("realloc error");
            for (int i = old; i < cap; i++)
                pfd[i] = (struct pollfd){ -1, POLLIN, 0 };
            pfd[0].fd = listenfd;
            for (int i = 0; i < nclients; i++)
                pfd[i + 1].fd = clients[i].fd;
        }
        int ready = poll(pfd, nclients + 1, -1);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            log_sys("poll error");
        }
        for (int i = 0; i < nclients && ready > 0; i++)
            if (clients[i].fd >= 0 && (pfd[i + 1].revents & (POLLIN | POLLHUP | POLLERR))) {
                ready--;
                on_client(i);
                pfd[i + 1].fd = clients[i].fd;
                pfd[i + 1].revents = 0;
            }
        if (pfd[0].revents & POLLIN) {
            uid_t uid;
            int fd = serv_accept(listenfd, &uid);
            if (fd < 0) {
                log_ret("serv_accept error: %d", fd);
                continue;
            }
            int i = client_add(fd, uid);
            if (i + 1 < cap)
                pfd[i + 1] = (struct pollfd){ fd, POLLIN, 0 };
            log_msg("new connection: uid %d, fd %d", (int)uid, fd);
        }
    }
}

int main(int argc, char *argv[])
{
    const char *sock = CS_OPEN;
    int c, debug = 0, use_poll = 0;
    while ((c = getopt(argc, argv, "dps:")) != -1)
        switch (c) {
        case 'd': debug = 1; break;
        case 'p': use_poll = 1; break;
        case 's': sock = optarg; break;
        default:  err_quit("usage: opend2 [-d] [-p] [-s socket]");
        }
    log_to_stderr = debug;
    if (!debug)
        daemonize("opend2");
    log_open("opend2", LOG_PID, LOG_USER);
    signal_restart(SIGPIPE, SIG_IGN);
    int listenfd = serv_listen(sock);
    if (listenfd < 0)
        log_sys("serv_listen error");
    /* other users must be able to connect; identity is checked per client */
    chmod(sock, 0666);
    if (use_poll)
        loop_poll(listenfd);
    else
        loop_select(listenfd);
}
