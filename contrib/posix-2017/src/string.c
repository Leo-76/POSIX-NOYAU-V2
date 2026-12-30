/* <string.h> / <strings.h> */
#include <errno.h>
#include <locale.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

void *memcpy(void *restrict d, const void *restrict s, size_t n) {
    unsigned char *a = d; const unsigned char *b = s;
    while (n--) *a++ = *b++;
    return d;
}
void *memmove(void *d, const void *s, size_t n) {
    unsigned char *a = d; const unsigned char *b = s;
    if ((uintptr_t)a < (uintptr_t)b) while (n--) *a++ = *b++;
    else while (n--) a[n] = b[n];
    return d;
}
void *memset(void *d, int c, size_t n) {
    unsigned char *a = d;
    while (n--) *a++ = (unsigned char)c;
    return d;
}
int memcmp(const void *x, const void *y, size_t n) {
    const unsigned char *a = x, *b = y;
    for (; n; n--, a++, b++) if (*a != *b) return *a - *b;
    return 0;
}
void *memchr(const void *s, int c, size_t n) {
    for (const unsigned char *p = s; n; n--, p++)
        if (*p == (unsigned char)c) return (void *)p;
    return NULL;
}
void *memccpy(void *restrict d, const void *restrict s, int c, size_t n) {
    unsigned char *a = d; const unsigned char *b = s;
    while (n--) if ((*a++ = *b++) == (unsigned char)c) return a;
    return NULL;
}
size_t strlen(const char *s) { const char *p = s; while (*p) p++; return (size_t)(p - s); }
size_t strnlen(const char *s, size_t n) { size_t i = 0; while (i < n && s[i]) i++; return i; }
char *stpcpy(char *restrict d, const char *restrict s) { while ((*d = *s++)) d++; return d; }
char *strcpy(char *restrict d, const char *restrict s) { stpcpy(d, s); return d; }
char *stpncpy(char *restrict d, const char *restrict s, size_t n) {
    size_t len = strnlen(s, n);
    memcpy(d, s, len);
    memset(d + len, 0, n - len);
    return d + len;
}
char *strncpy(char *restrict d, const char *restrict s, size_t n) { stpncpy(d, s, n); return d; }
char *strcat(char *restrict d, const char *restrict s) { strcpy(d + strlen(d), s); return d; }
char *strncat(char *restrict d, const char *restrict s, size_t n) {
    char *p = d + strlen(d); size_t len = strnlen(s, n);
    memcpy(p, s, len); p[len] = 0;
    return d;
}
int strcmp(const char *a, const char *b) {
    while (*a && *a == *b) a++, b++;
    return (unsigned char)*a - (unsigned char)*b;
}
int strncmp(const char *a, const char *b, size_t n) {
    for (; n; n--, a++, b++)
        if (*a != *b || !*a) return (unsigned char)*a - (unsigned char)*b;
    return 0;
}
/* Only the POSIX locale collation is provided. */
int strcoll(const char *a, const char *b) { return strcmp(a, b); }
int strcoll_l(const char *a, const char *b, locale_t l) { (void)l; return strcmp(a, b); }
size_t strxfrm(char *restrict d, const char *restrict s, size_t n) {
    size_t len = strlen(s);
    if (len < n) strcpy(d, s);
    return len;
}
size_t strxfrm_l(char *restrict d, const char *restrict s, size_t n, locale_t l) { (void)l; return strxfrm(d, s, n); }
char *strchr(const char *s, int c) {
    for (;; s++) {
        if (*s == (char)c) return (char *)s;
        if (!*s) return NULL;
    }
}
char *strrchr(const char *s, int c) {
    const char *r = NULL;
    do if (*s == (char)c) r = s; while (*s++);
    return (char *)r;
}
static size_t span(const char *s, const char *set, int accept) {
    unsigned char map[256] = {0};
    while (*set) map[(unsigned char)*set++] = 1;
    size_t i = 0;
    while (s[i] && map[(unsigned char)s[i]] == accept) i++;
    return i;
}
size_t strspn(const char *s, const char *set) { return span(s, set, 1); }
size_t strcspn(const char *s, const char *set) { return span(s, set, 0); }
char *strpbrk(const char *s, const char *set) { s += strcspn(s, set); return *s ? (char *)s : NULL; }
char *strstr(const char *h, const char *n) {
    size_t len = strlen(n);
    if (!len) return (char *)h;
    for (; *h; h++) if (!strncmp(h, n, len)) return (char *)h;
    return NULL;
}
char *strtok_r(char *restrict s, const char *restrict sep, char **restrict save) {
    if (!s && !(s = *save)) return NULL;
    s += strspn(s, sep);
    if (!*s) { *save = NULL; return NULL; }
    char *e = s + strcspn(s, sep);
    if (*e) { *e = 0; *save = e + 1; } else *save = NULL;
    return s;
}
char *strtok(char *restrict s, const char *restrict sep) { static char *save; return strtok_r(s, sep, &save); }
char *strndup(const char *s, size_t n) {
    size_t len = strnlen(s, n);
    char *d = malloc(len + 1);
    if (d) { memcpy(d, s, len); d[len] = 0; }
    return d;
}
char *strdup(const char *s) { return strndup(s, SIZE_MAX); }

static const char *errtext(int e) {
    switch (e) {
    case 0: return "Success";
#define E(c, m) case c: return m;
    E(E2BIG,"Argument list too long") E(EACCES,"Permission denied") E(EADDRINUSE,"Address already in use")
    E(EADDRNOTAVAIL,"Cannot assign requested address") E(EAFNOSUPPORT,"Address family not supported by protocol")
    E(EAGAIN,"Resource temporarily unavailable") E(EALREADY,"Operation already in progress") E(EBADF,"Bad file descriptor")
    E(EBADMSG,"Bad message") E(EBUSY,"Device or resource busy") E(ECANCELED,"Operation canceled") E(ECHILD,"No child processes")
    E(ECONNABORTED,"Software caused connection abort") E(ECONNREFUSED,"Connection refused") E(ECONNRESET,"Connection reset by peer")
    E(EDEADLK,"Resource deadlock avoided") E(EDESTADDRREQ,"Destination address required") E(EDOM,"Numerical argument out of domain")
    E(EDQUOT,"Disk quota exceeded") E(EEXIST,"File exists") E(EFAULT,"Bad address") E(EFBIG,"File too large")
    E(EHOSTUNREACH,"No route to host") E(EIDRM,"Identifier removed") E(EILSEQ,"Invalid or incomplete multibyte or wide character")
    E(EINPROGRESS,"Operation now in progress") E(EINTR,"Interrupted system call") E(EINVAL,"Invalid argument")
    E(EIO,"Input/output error") E(EISCONN,"Transport endpoint is already connected") E(EISDIR,"Is a directory")
    E(ELOOP,"Too many levels of symbolic links") E(EMFILE,"Too many open files") E(EMLINK,"Too many links")
    E(EMSGSIZE,"Message too long") E(ENAMETOOLONG,"File name too long") E(ENETDOWN,"Network is down")
    E(ENETRESET,"Network dropped connection on reset") E(ENETUNREACH,"Network is unreachable") E(ENFILE,"Too many open files in system")
    E(ENOBUFS,"No buffer space available") E(ENODEV,"No such device") E(ENOENT,"No such file or directory")
    E(ENOEXEC,"Exec format error") E(ENOLCK,"No locks available") E(ENOLINK,"Link has been severed") E(ENOMEM,"Cannot allocate memory")
    E(ENOMSG,"No message of desired type") E(ENOPROTOOPT,"Protocol not available") E(ENOSPC,"No space left on device")
    E(ENOSYS,"Function not implemented") E(ENOTCONN,"Transport endpoint is not connected") E(ENOTDIR,"Not a directory")
    E(ENOTEMPTY,"Directory not empty") E(ENOTRECOVERABLE,"State not recoverable") E(ENOTSOCK,"Socket operation on non-socket")
    E(ENOTSUP,"Operation not supported") E(ENOTTY,"Inappropriate ioctl for device") E(ENXIO,"No such device or address")
    E(EOVERFLOW,"Value too large for defined data type") E(EOWNERDEAD,"Owner died") E(EPERM,"Operation not permitted")
    E(EPIPE,"Broken pipe") E(EPROTO,"Protocol error") E(EPROTONOSUPPORT,"Protocol not supported")
    E(EPROTOTYPE,"Protocol wrong type for socket") E(ERANGE,"Numerical result out of range") E(EROFS,"Read-only file system")
    E(ESPIPE,"Illegal seek") E(ESRCH,"No such process") E(ESTALE,"Stale file handle") E(ETIMEDOUT,"Connection timed out")
    E(ETXTBSY,"Text file busy") E(EXDEV,"Invalid cross-device link")
#undef E
    }
    return NULL;
}
int strerror_r(int e, char *buf, size_t n) {
    const char *m = errtext(e);
    char tmp[32];
    if (!m) { snprintf(tmp, sizeof tmp, "Unknown error %d", e); }
    const char *s = m ? m : tmp;
    size_t len = strlen(s);
    if (n) { size_t c = len < n ? len : n - 1; memcpy(buf, s, c); buf[c] = 0; }
    if (len >= n) return ERANGE;
    return m ? 0 : EINVAL;
}
char *strerror(int e) { static char buf[96]; strerror_r(e, buf, sizeof buf); return buf; }
char *strerror_l(int e, locale_t l) { (void)l; return strerror(e); }

char *strsignal(int s) {
    static const char *const names[] = {
        [SIGHUP]="Hangup",[SIGINT]="Interrupt",[SIGQUIT]="Quit",[SIGILL]="Illegal instruction",
        [SIGTRAP]="Trace/breakpoint trap",[SIGABRT]="Aborted",[SIGBUS]="Bus error",[SIGFPE]="Floating point exception",
        [SIGKILL]="Killed",[SIGUSR1]="User defined signal 1",[SIGSEGV]="Segmentation fault",
        [SIGUSR2]="User defined signal 2",[SIGPIPE]="Broken pipe",[SIGALRM]="Alarm clock",[SIGTERM]="Terminated",
        [SIGCHLD]="Child exited",[SIGCONT]="Continued",[SIGSTOP]="Stopped (signal)",[SIGTSTP]="Stopped",
        [SIGTTIN]="Stopped (tty input)",[SIGTTOU]="Stopped (tty output)",[SIGURG]="Urgent I/O condition",
        [SIGXCPU]="CPU time limit exceeded",[SIGXFSZ]="File size limit exceeded",[SIGVTALRM]="Virtual timer expired",
        [SIGPROF]="Profiling timer expired",[SIGWINCH]="Window changed",[SIGPOLL]="I/O possible",[SIGSYS]="Bad system call"};
    static char buf[32];
    if (s > 0 && s < (int)(sizeof names / sizeof *names) && names[s]) return (char *)names[s];
    snprintf(buf, sizeof buf, "Unknown signal %d", s);
    return buf;
}

/* strings.h */
static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int strncasecmp(const char *a, const char *b, size_t n) {
    for (; n; n--, a++, b++) {
        int x = lower((unsigned char)*a), y = lower((unsigned char)*b);
        if (x != y || !x) return x - y;
    }
    return 0;
}
int strcasecmp(const char *a, const char *b) { return strncasecmp(a, b, SIZE_MAX); }
int strcasecmp_l(const char *a, const char *b, locale_t l) { (void)l; return strcasecmp(a, b); }
int strncasecmp_l(const char *a, const char *b, size_t n, locale_t l) { (void)l; return strncasecmp(a, b, n); }
int ffs(int v) { for (unsigned u = (unsigned)v, i = 1; u; u >>= 1, i++) if (u & 1) return (int)i; return 0; }
