/* Common declarations for every program of this project. */
#ifndef APUE_H
#define APUE_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define MAXLINE 4096
#define FILE_MODE (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH)
#define DIR_MODE  (FILE_MODE | S_IXUSR | S_IXGRP | S_IXOTH)

typedef void Sigfunc(int);

/* diagnostics (error.c) */
void err_ret(const char *fmt, ...);
void err_msg(const char *fmt, ...);
_Noreturn void err_sys(const char *fmt, ...);
_Noreturn void err_quit(const char *fmt, ...);
_Noreturn void err_dump(const char *fmt, ...);
_Noreturn void err_exit(int error, const char *fmt, ...);
void err_cont(int error, const char *fmt, ...);
void log_open(const char *ident, int option, int facility);
void log_msg(const char *fmt, ...);
void log_ret(const char *fmt, ...);
_Noreturn void log_sys(const char *fmt, ...);
_Noreturn void log_quit(const char *fmt, ...);
_Noreturn void log_exit(int error, const char *fmt, ...);
extern int log_to_stderr;

/* I/O, files, limits */
char *path_alloc(size_t *sizep);
long open_max(void);
void set_fl(int fd, int flags);
void clr_fl(int fd, int flags);
int set_cloexec(int fd);
ssize_t readn(int fd, void *buf, size_t n);
ssize_t writen(int fd, const void *buf, size_t n);

/* record locks */
int lock_reg(int fd, int cmd, int type, off_t offset, int whence, off_t len);
pid_t lock_test(int fd, int type, off_t offset, int whence, off_t len);
#define read_lock(fd, o, w, l)    lock_reg(fd, F_SETLK, F_RDLCK, o, w, l)
#define readw_lock(fd, o, w, l)   lock_reg(fd, F_SETLKW, F_RDLCK, o, w, l)
#define write_lock(fd, o, w, l)   lock_reg(fd, F_SETLK, F_WRLCK, o, w, l)
#define writew_lock(fd, o, w, l)  lock_reg(fd, F_SETLKW, F_WRLCK, o, w, l)
#define un_lock(fd, o, w, l)      lock_reg(fd, F_SETLK, F_UNLCK, o, w, l)
int lockfile(int fd);

/* processes and signals */
Sigfunc *signal_restart(int signo, Sigfunc *func);
Sigfunc *signal_intr(int signo, Sigfunc *func);
void pr_exit(int status);
void pr_mask(const char *str);
void TELL_WAIT(void);
void TELL_PARENT(pid_t ppid);
void TELL_CHILD(pid_t pid);
void WAIT_PARENT(void);
void WAIT_CHILD(void);
void daemonize(const char *cmd);
void sleep_us(unsigned int usec);
int apue_system(const char *cmd);
_Noreturn void apue_abort(void);
unsigned int apue_sleep(unsigned int seconds);
FILE *apue_popen(const char *cmd, const char *type);
int apue_pclose(FILE *fp);

/* descriptor passing and local sockets */
int fd_pipe(int fd[2]);
int send_fd(int fd, int fd_to_send);
int send_err(int fd, int status, const char *msg);
int recv_fd(int fd, ssize_t (*userfunc)(int, const void *, size_t));
int serv_listen(const char *name);
int serv_accept(int listenfd, uid_t *uidptr);
int cli_conn(const char *name);
int buf_args(char *buf, int (*optfunc)(int, char **));

/* Internet sockets */
int connect_retry(int domain, int type, int protocol, const struct sockaddr *addr, socklen_t alen);
int initserver(int type, const struct sockaddr *addr, socklen_t alen, int qlen);
int tcp_connect(const char *host, const char *service);

/* terminals */
int tty_cbreak(int fd);
int tty_raw(int fd);
int tty_reset(int fd);
void tty_atexit(void);
int ptym_open(char *pts_name, size_t pts_namesz);
int ptys_open(const char *pts_name);
pid_t pty_fork(int *ptrfdm, char *slave_name, size_t slave_namesz,
               const struct termios *slave_termios, const struct winsize *slave_winsize);

#endif
