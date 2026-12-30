#ifndef U_H
#define U_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <abi.h>
long appel(long n, long a, long b, long c);
static inline _Noreturn void quitte(int c) { appel(SYS_exit, c, 0, 0); for (;;) ; }
#define fork()        ((int)appel(SYS_fork, 0, 0, 0))
#define execv(p, av)  ((int)appel(SYS_exec, (long)(p), (long)(av), 0))
#define attend(st)    ((int)appel(SYS_wait, (long)(st), 0, 0))
#define recolte()     ((int)appel(SYS_wait, 0, 1, 0))   /* un fils fini, sans attendre ; 0 ou -1 : aucun */
#define getpid()      ((int)appel(SYS_getpid, 0, 0, 0))
#define lit(d, p, n)  appel(SYS_read, d, (long)(p), n)
#define ecrit(d, p, n) appel(SYS_write, d, (long)(p), n)
#define sbrk(n)       ((void *)appel(SYS_sbrk, n, 0, 0))
#define tue(p, s)     ((int)appel(SYS_kill, p, s, 0))
#define dort(t)       appel(SYS_dort, t, 0, 0)          /* en tics de 10 ms */
#define tics()        appel(SYS_tics, 0, 0, 0)
#define eteint()      appel(SYS_eteint, 0, 0, 0)
#define nice(n)       appel(SYS_nice, n, 0, 0)
#define stats(s)      appel(SYS_stats, (long)(s), 0, 0)
#define ouvre(c, o)   ((int)appel(SYS_open, (long)(c), o, 0))
#define ferme(d)      ((int)appel(SYS_close, d, 0, 0))
#define dup2(a, b)    ((int)appel(SYS_dup2, a, b, 0))
#define pipe(d)       ((int)appel(SYS_pipe, (long)(d), 0, 0))
#define mkdir(c)      ((int)appel(SYS_mkdir, (long)(c), 0, 0))
#define unlink(c)     ((int)appel(SYS_unlink, (long)(c), 0, 0))
#define entree(d, i, e) ((int)appel(SYS_entree, d, i, (long)(e)))
#define stat_(c, e)   ((int)appel(SYS_stat, (long)(c), (long)(e), 0))
#define chdir(c)      ((int)appel(SYS_chdir, (long)(c), 0, 0))
#define sync()        appel(SYS_sync, 0, 0, 0)
#define prise(t)      ((int)appel(SYS_prise, t, 0, 0))
#define lie(d, n)     ((int)appel(SYS_lie, d, (long)(n), 0))
#define ecoute(d, n)  ((int)appel(SYS_ecoute, d, n, 0))
#define connecte(d, n) ((int)appel(SYS_connecte, d, (long)(n), 0))
#define accepte(d)    ((int)appel(SYS_accepte, d, 0, 0))
#define groupe(p, g)  ((int)appel(SYS_groupe, p, g, 0))
#define avant_plan(g) appel(SYS_avant, g, 0, 0)
#define ignore(s, v)  appel(SYS_ignore, s, v, 0)
#define proc_info(i, p) ((int)appel(SYS_proc, i, (long)(p), 0))
#define ping(ip, n)   appel(SYS_ping, (long)(ip), n, 0)
#define tcp(ip, port) ((int)appel(SYS_tcp, (long)(ip), port, 0))
void printf(const char *f, ...) __attribute__((format(printf, 1, 2)));
void fdprintf(int fd, const char *f, ...) __attribute__((format(printf, 2, 3)));
int main(int argc, char **argv);
#endif
