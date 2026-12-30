/* <sys/socket.h>; every function is prefixed with px_. */
#ifndef PX_SOCKET_H
#define PX_SOCKET_H

#include <sys/socket.h>
#include <sys/types.h>

int px_accept(int fd, struct sockaddr *restrict addr, socklen_t *restrict len);
int px_accept4(int fd, struct sockaddr *restrict addr, socklen_t *restrict len, int flags);
int px_bind(int fd, const struct sockaddr *addr, socklen_t len);
int px_connect(int fd, const struct sockaddr *addr, socklen_t len);
int px_getpeername(int fd, struct sockaddr *restrict addr, socklen_t *restrict len);
int px_getsockname(int fd, struct sockaddr *restrict addr, socklen_t *restrict len);
int px_getsockopt(int fd, int level, int name, void *restrict value, socklen_t *restrict len);
int px_listen(int fd, int backlog);
ssize_t px_recv(int fd, void *buf, size_t n, int flags);
ssize_t px_recvfrom(int fd, void *restrict buf, size_t n, int flags, struct sockaddr *restrict addr, socklen_t *restrict len);
ssize_t px_recvmsg(int fd, struct msghdr *msg, int flags);
ssize_t px_send(int fd, const void *buf, size_t n, int flags);
ssize_t px_sendmsg(int fd, const struct msghdr *msg, int flags);
ssize_t px_sendto(int fd, const void *buf, size_t n, int flags, const struct sockaddr *addr, socklen_t len);
int px_setsockopt(int fd, int level, int name, const void *value, socklen_t len);
int px_shutdown(int fd, int how);
int px_sockatmark(int fd);
int px_socket(int domain, int type, int protocol);
int px_socketpair(int domain, int type, int protocol, int fd[2]);

#endif
