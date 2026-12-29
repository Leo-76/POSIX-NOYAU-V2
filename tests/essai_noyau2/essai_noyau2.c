/* essais : pidfd, splice, affinite (sys/kern/pidfd.c, splice.c, affinite.c) */
#include <libc.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>

static int total, echecs;
#define V(c) do { total++; if (!(c)) { echecs++; printf("ECHEC ligne %d : %s (errno %d)\n", __LINE__, #c, errno); } } while (0)

static void processus(void)
{
    int st;
    pid_t p = fork();
    if (!p) { pause(); _exit(0); }
    int fd = (int)syscall(SYS_pidfd_open, p, 0, 0);
    V(fd >= 0);
    struct pollfd s = { fd, POLLIN, 0 };
    V(poll(&s, 1, 0) == 0);                                 /* il vit encore */
    V(!syscall(SYS_pidfd_send_signal, fd, SIGTERM, 0));
    V(poll(&s, 1, 2000) == 1 && s.revents & POLLIN);
    V(waitpid(p, &st, 0) == p && WIFSIGNALED(st) && WTERMSIG(st) == SIGTERM);
    V(syscall(SYS_pidfd_send_signal, fd, SIGTERM, 0) == -1 && errno == ESRCH);
    close(fd);
    V(syscall(SYS_pidfd_open, 29999, 0, 0) == -1 && errno == ESRCH);
}

static void deplacements(void)
{
    char t[32] = { 0 };
    int a = open("/tmp/sp_a", O_CREAT | O_TRUNC | O_RDWR, 0600), b = open("/tmp/sp_b", O_CREAT | O_TRUNC | O_RDWR, 0600);
    int p[2], q[2];
    V(a >= 0 && b >= 0 && !pipe(p) && !pipe(q));
    V(write(a, "bonjour", 7) == 7 && !lseek(a, 0, SEEK_SET));
    V(syscall(SYS_splice, a, p[1], 100) == 7);              /* fichier vers tube */
    V(syscall(SYS_splice, p[0], q[1], 100) == 7);           /* tube vers tube */
    V(syscall(SYS_splice, q[0], b, 100) == 7);              /* tube vers fichier */
    V(!lseek(b, 0, SEEK_SET) && read(b, t, sizeof t) == 7 && !memcmp(t, "bonjour", 7));
    V(syscall(SYS_splice, a, b, 10) == -1 && errno == EINVAL);  /* aucun tube */
    V(syscall(SYS_splice, a, p[1], 10) == 0);               /* fin du fichier */
    close(a); close(b); close(p[0]); close(p[1]); close(q[0]); close(q[1]);
    unlink("/tmp/sp_a"); unlink("/tmp/sp_b");
}

static void processeurs(void)
{
    unsigned long m = 0;
    unsigned cpu = 7;
    V(!syscall(SYS_getaffinity, (long)&m, 0, 0) && m == 1);
    V(!syscall(SYS_setaffinity, (long)&m, 0, 0));
    m = 2;
    V(syscall(SYS_setaffinity, (long)&m, 0, 0) == -1 && errno == EINVAL);
    V(!syscall(SYS_getcpu, (long)&cpu, 0, 0) && cpu == 0);
}

int main(void)
{
    processus();
    deplacements();
    processeurs();
    printf("essai_noyau2 : %d/%d\n", total - echecs, total);
    return echecs != 0;
}
