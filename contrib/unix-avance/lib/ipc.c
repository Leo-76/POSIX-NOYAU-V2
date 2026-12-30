#include "apue.h"
#include <netdb.h>
#include <stddef.h>
#include <sys/un.h>

#define QLEN 10

int fd_pipe(int fd[2]) { return socketpair(AF_UNIX, SOCK_STREAM, 0, fd); }

/*
 * Protocol: a message ends with a zero byte followed by a status byte.
 * Status 0 carries a descriptor, anything else is an error code.
 */
int send_fd(int fd, int fd_to_send)
{
    char buf[2] = { 0, 0 };
    struct iovec iov = { buf, 2 };
    struct msghdr msg = { .msg_iov = &iov, .msg_iovlen = 1 };
    union { struct cmsghdr h; char space[CMSG_SPACE(sizeof(int))]; } ctl;

    if (fd_to_send < 0) {
        buf[1] = (char)(fd_to_send == -256 ? 1 : -fd_to_send);
    } else {
        memset(&ctl, 0, sizeof ctl);
        msg.msg_control = ctl.space;
        msg.msg_controllen = sizeof ctl.space;
        struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
        c->cmsg_level = SOL_SOCKET;
        c->cmsg_type = SCM_RIGHTS;
        c->cmsg_len = CMSG_LEN(sizeof(int));
        memcpy(CMSG_DATA(c), &fd_to_send, sizeof(int));
    }
    return sendmsg(fd, &msg, 0) == 2 ? 0 : -1;
}

int send_err(int fd, int status, const char *msg)
{
    size_t n = strlen(msg);
    if (n > 0 && writen(fd, msg, n) != (ssize_t)n)
        return -1;
    if (status >= 0)
        status = -1;
    return send_fd(fd, status);
}

int recv_fd(int fd, ssize_t (*userfunc)(int, const void *, size_t))
{
    char buf[MAXLINE];
    union { struct cmsghdr h; char space[CMSG_SPACE(sizeof(int))]; } ctl;
    int newfd = -1, saw_nul = 0;

    for (;;) {
        struct iovec iov = { buf, sizeof buf };
        struct msghdr msg = { .msg_iov = &iov, .msg_iovlen = 1,
                              .msg_control = ctl.space, .msg_controllen = sizeof ctl.space };
        ssize_t n = recvmsg(fd, &msg, 0);
        if (n < 0) {
            err_ret("recvmsg error");
            return -1;
        }
        if (n == 0) {
            err_ret("connection closed by server");
            return -1;
        }
        struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
        if (c != NULL && c->cmsg_level == SOL_SOCKET && c->cmsg_type == SCM_RIGHTS)
            memcpy(&newfd, CMSG_DATA(c), sizeof(int));

        ssize_t i = 0, text = n;
        if (!saw_nul) {
            char *nul = memchr(buf, 0, (size_t)n);
            if (nul != NULL) {
                saw_nul = 1;
                text = nul - buf;
                i = text + 1;
            }
        } else {
            text = 0;
        }
        if (text > 0 && userfunc != NULL && userfunc(STDERR_FILENO, buf, (size_t)text) != text)
            return -1;
        if (saw_nul && i < n) {
            int status = (unsigned char)buf[i];
            if (status == 0)
                return newfd < 0 ? -1 : newfd;
            if (newfd >= 0)
                close(newfd);
            return -status;
        }
    }
}

static socklen_t unix_addr(struct sockaddr_un *un, const char *name)
{
    memset(un, 0, sizeof *un);
    un->sun_family = AF_UNIX;
    strncpy(un->sun_path, name, sizeof un->sun_path - 1);
    return (socklen_t)(offsetof(struct sockaddr_un, sun_path) + strlen(un->sun_path));
}

static int fail(int fd, int rval)
{
    int e = errno;
    close(fd);
    errno = e;
    return rval;
}

int serv_listen(const char *name)
{
    struct sockaddr_un un;
    if (strlen(name) >= sizeof un.sun_path) {
        errno = ENAMETOOLONG;
        return -1;
    }
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
        return -2;
    unlink(name);
    socklen_t len = unix_addr(&un, name);
    if (bind(fd, (struct sockaddr *)&un, len) < 0)
        return fail(fd, -3);
    if (listen(fd, QLEN) < 0)
        return fail(fd, -4);
    return fd;
}

/*
 * Accept and identify the client with SO_PEERCRED. The kernel vouches for the
 * uid, so no client-named file has to be trusted, stat'ed or unlinked (the
 * book's portable method does all three).
 */
int serv_accept(int listenfd, uid_t *uidptr)
{
    struct ucred cred;
    socklen_t len = sizeof cred;
    int fd = accept(listenfd, NULL, NULL);
    if (fd < 0)
        return -1;
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) < 0)
        return fail(fd, -2);
    if (uidptr != NULL)
        *uidptr = cred.uid;
    return fd;
}

int cli_conn(const char *name)
{
    struct sockaddr_un srv;
    if (strlen(name) >= sizeof srv.sun_path) {
        errno = ENAMETOOLONG;
        return -1;
    }
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;
    socklen_t len = unix_addr(&srv, name);
    if (connect(fd, (struct sockaddr *)&srv, len) < 0)
        return fail(fd, -4);
    return fd;
}

/* Split buf on white space into argv[] and hand it to optfunc. */
int buf_args(char *buf, int (*optfunc)(int, char **))
{
    char *argv[64], *save;
    int argc = 0;
    if (strtok_r(buf, " \t\n", &save) == NULL)
        return -1;
    argv[0] = buf;
    char *p;
    while ((p = strtok_r(NULL, " \t\n", &save)) != NULL) {
        if (++argc >= 63)
            return -1;
        argv[argc] = p;
    }
    argv[++argc] = NULL;
    return optfunc(argc, argv);
}

/* exponential backoff; a fresh socket per attempt keeps this portable */
int connect_retry(int domain, int type, int protocol, const struct sockaddr *addr, socklen_t alen)
{
    for (int sec = 1; sec <= 64; sec <<= 1) {
        int fd = socket(domain, type, protocol);
        if (fd < 0)
            return -1;
        if (connect(fd, addr, alen) == 0)
            return fd;
        close(fd);
        if (sec <= 32)
            sleep((unsigned)sec);
    }
    return -1;
}

int initserver(int type, const struct sockaddr *addr, socklen_t alen, int qlen)
{
    int reuse = 1;
    int fd = socket(addr->sa_family, type, 0);
    if (fd < 0)
        return -1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse) < 0 ||
        bind(fd, addr, alen) < 0 ||
        ((type == SOCK_STREAM || type == SOCK_SEQPACKET) && listen(fd, qlen) < 0))
        return fail(fd, -1);
    return fd;
}

int tcp_connect(const char *host, const char *service)
{
    struct addrinfo hint = { .ai_socktype = SOCK_STREAM }, *list, *ai;
    int e = getaddrinfo(host, service, &hint, &list);
    if (e != 0)
        err_quit("getaddrinfo %s %s: %s", host, service, gai_strerror(e));
    int fd = -1;
    for (ai = list; ai != NULL && fd < 0; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd >= 0 && connect(fd, ai->ai_addr, ai->ai_addrlen) < 0) {
            close(fd);
            fd = -1;
        }
    }
    freeaddrinfo(list);
    return fd;
}
