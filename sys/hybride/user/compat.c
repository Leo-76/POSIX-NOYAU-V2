/* Essais des appels Linux et XNU, faits depuis le mode utilisateur. */
#include "u.h"
#include <compat.h>
#define VERIF(nom, c) printf("ESSAI %s %s\n", nom, (c) ? "OK" : "ECHEC")

static long appel5(long n, long a, long b, long c, long d, long e)
{
    long r;
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e, r9 __asm__("r9") = 2000;   /* kevent : delai */
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "memory");
    return r;
}
#define A(...) A_(__VA_ARGS__, 0, 0, 0, 0, 0)
#define A_(n, a, b, c, d, e, ...) appel5(n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e))

static int fin_de(void) { int st = -1; return attend(&st) < 0 ? -1 : st; }

static void evenements(void)
{
    uint64_t x = 0, un = 1;
    int e = (int)A(SYS_eventfd, 3, GL_NONBLOCK);
    VERIF("eventfd", e >= 0 && lit(e, &x, 8) == 8 && x == 3 && lit(e, &x, 8) == -EAGAIN
          && ecrit(e, &un, 8) == 8 && lit(e, &x, 8) == 8 && x == 1);
    int b = (int)A(SYS_eventfd, 0, 0);
    if (!fork()) { dort(5); ecrit(b, &un, 8); quitte(0); }
    VERIF("eventfd-attente", lit(b, &x, 8) == 8 && x == 1);
    fin_de(); ferme(b);

    int t = (int)A(SYS_timerfd_create, HORLOGE_MONOTONE, 0);
    struct minuteur m = { 10, 10 };
    long d = tics();
    VERIF("timerfd", !A(SYS_timerfd_settime, t, 0, &m, 0) && lit(t, &x, 8) == 8 && x == 1 && tics() - d >= 10);
    m = (struct minuteur){ 0, 0 };
    A(SYS_timerfd_settime, t, 0, &m, 0);

    A(SYS_masque, 1u << 15);
    int s = (int)A(SYS_signalfd, -1, 1u << 15, 0);
    struct signal_lu sg = { 0 };
    tue(getpid(), 15);
    VERIF("signalfd", s >= 0 && lit(s, &sg, sizeof sg) == sizeof sg && sg.signo == 15);
    ferme(s);
    A(SYS_masque, 0);

    int ep = (int)A(SYS_epoll_create, 0), tube[2];
    pipe(tube);
    struct epoll_event ev = { EPOLLIN, 7 }, ev2 = { EPOLLIN, 9 }, out[4];
    A(SYS_epoll_ctl, ep, EPOLL_CTL_ADD, tube[0], &ev);
    A(SYS_epoll_ctl, ep, EPOLL_CTL_ADD, e, &ev2);
    d = tics();
    int rien = A(SYS_epoll_wait, ep, out, 4, 100) == 0 && tics() - d >= 10;
    if (!fork()) { dort(5); ecrit(tube[1], "x", 1); quitte(0); }
    VERIF("epoll", rien && A(SYS_epoll_wait, ep, out, 4, 2000) == 1 && out[0].data == 7 && out[0].events & EPOLLIN);
    fin_de();
    ferme(tube[0]); ferme(tube[1]); ferme(ep); ferme(e); ferme(t);

    int in = (int)A(SYS_inotify_init, GL_NONBLOCK);
    int wd = (int)A(SYS_inotify_add_watch, in, "/tmp", IN_CREATE | IN_DELETE | IN_MODIFY);
    int f = ouvre("/tmp/vu", O_ECR | O_CREE);
    ecrit(f, "a", 1); ferme(f); unlink("/tmp/vu");
    struct inotify_evt ie[8];
    long n = lit(in, ie, sizeof ie) / (long)sizeof *ie;
    VERIF("inotify", wd == 1 && n == 3 && ie[0].masque == IN_CREATE && ie[1].masque == IN_MODIFY
          && ie[2].masque == IN_DELETE && !strcmp(ie[0].nom, "vu") && !strcmp(ie[1].nom, "vu"));
    ferme(in);
}

static void memoire(void)
{
    char *p = (char *)A(SYS_mmap, 8192, PROT_READ | PROT_WRITE);
    unsigned char vec[4] = { 9, 9, 9, 9 };
    p[0] = 'a';
    VERIF("mmap-mincore", (long)p > 0 && !A(SYS_mincore, p, 8192, vec) && vec[0] == 1 && vec[1] == 0);
    char *q = (char *)A(SYS_mmap, 4096, PROT_READ);             /* bloque l'agrandissement sur place */
    char *r = (char *)A(SYS_mremap, p, 8192, 65536, MREMAP_MAYMOVE);
    r[60000] = 'z';
    VERIF("mremap", q == p + 8192 && (long)r > 0 && r != p && r[0] == 'a' && r[60000] == 'z');
    VERIF("madvise", !A(SYS_madvise, r, 4096, MADV_DONTNEED) && r[0] == 0 && r[60000] == 'z');
    if (!fork()) { q[0] = 1; quitte(0); }
    VERIF("projection-lecture-seule", fin_de() == 139);
    VERIF("munmap", !A(SYS_munmap, r, 65536) && !A(SYS_munmap, q, 4096));

    int m = (int)A(SYS_memfd_create, "essai", 0), c = ouvre("/tmp/copie", O_LECT | O_ECR | O_CREE);
    long debut = 0, vers = 0;
    char t[8] = "";
    ecrit(m, "contenu", 7);
    VERIF("memfd-copy_file_range", m >= 0 && A(SYS_copy_file_range, m, &debut, c, &vers, 100) == 7
          && debut == 7 && lit(c, t, 7) == 7 && !strcmp(t, "contenu"));
    ferme(m); ferme(c);
}

static void fichiers(void)
{
    int a = ouvre("/tmp/copie", O_LECT), b = ouvre("/tmp/copie", O_LECT);
    int ok = !A(SYS_flock, a, LOCK_EX) && A(SYS_flock, b, LOCK_SH | LOCK_NB) == -EAGAIN;
    if (!fork()) { dort(5); A(SYS_flock, a, LOCK_UN); quitte(0); }
    VERIF("flock", ok && !A(SYS_flock, b, LOCK_EX));
    fin_de(); ferme(a); ferme(b);

    char v[16] = "", liste[64] = "";
    VERIF("xattr", !A(SYS_setxattr, "/tmp/copie", "user.auteur", "moi", 3, XATTR_CREATE)
          && A(SYS_setxattr, "/tmp/copie", "user.auteur", "x", 1, XATTR_CREATE) == -EEXIST
          && A(SYS_getxattr, "/tmp/copie", "user.auteur", v, sizeof v, 0) == 3 && !strcmp(v, "moi")
          && A(SYS_listxattr, "/tmp/copie", liste, sizeof liste, 0) == 12 && !strcmp(liste, "user.auteur")
          && !A(SYS_removexattr, "/tmp/copie", "user.auteur", 0)
          && A(SYS_getxattr, "/tmp/copie", "user.auteur", v, sizeof v, 0) == -ENODATA
          && A(SYS_setxattr, "/etc/motd", "user.a", "b", 1, 0) == -ENOTSUP);
    unlink("/tmp/copie");
}

static void processus(void)
{
    char nom[16] = "";
    VERIF("prctl-nom", !A(SYS_prctl, PR_SET_NAME, "un-nom-beaucoup-trop-long") && !A(SYS_prctl, PR_GET_NAME, nom)
          && !strcmp(nom, "un-nom-beaucoup"));
    /* le petit-fils demande un signal a la mort de son pere, et tient un tube ouvert tant qu'il vit */
    int t[2];
    pipe(t);
    if (!fork()) {
        if (!fork()) { ferme(t[0]); A(SYS_prctl, PR_SET_PDEATHSIG, 15); ecrit(t[1], "p", 1); dort(100000); quitte(0); }
        dort(10);
        quitte(0);
    }
    ferme(t[1]);
    char c;
    long d = tics();
    int ok = lit(t[0], &c, 1) == 1 && lit(t[0], &c, 1) == 0 && tics() - d < 100;
    fin_de(); ferme(t[0]);
    VERIF("prctl-mort-du-pere", ok);

    int l = prise(1);
    lie(l, "multi"); ecoute(l, 1);
    if (!fork()) {
        int k = prise(1);
        connecte(k, "multi");
        struct msg_multi m[2] = { { "un", 2, 0 }, { "deux", 4, 0 } };
        quitte(A(SYS_sendmmsg, k, m, 2, 0) == 2 && m[1].fait == 4 ? 0 : 1);
    }
    int k = accepte(l);
    int envoye = fin_de() == 0;
    char un[2], deux[4];
    struct msg_multi m[2] = { { un, 2, 0 }, { deux, 4, 0 } };
    VERIF("sockets-multiples", envoye && A(SYS_recvmmsg, k, m, 2, MSG_WAITFORONE) == 2
          && !memcmp(un, "un", 2) && !memcmp(deux, "deux", 4));
    ferme(k); ferme(l);

    struct sysinfo si;
    VERIF("sysinfo", !A(SYS_sysinfo, &si) && si.totalram == 128ul << 20 && si.freeram < si.totalram && si.procs >= 3);
}

static void mach(void)
{
    struct host_basic_info h;
    VERIF("host_info", A(SYS_host_info, HOST_BASIC_INFO, &h, sizeof h) == sizeof h && h.max_cpus == 1);
    uint64_t t0 = 0, t1 = 0, cal = 0, echeance;
    A(SYS_mach_clock, MACH_CLOCK_LIT, SYSTEM_CLOCK, &t0);
    echeance = t0 + 100000000;
    A(SYS_mach_clock, MACH_CLOCK_ATTEND, SYSTEM_CLOCK, &echeance);
    A(SYS_mach_clock, MACH_CLOCK_LIT, SYSTEM_CLOCK, &t1);
    A(SYS_mach_clock, MACH_CLOCK_LIT, CALENDAR_CLOCK, &cal);
    VERIF("horloges", t1 >= echeance && cal / NSEC_PER_SEC > 1700000000);

    semaphore_t sem = 0;
    struct semaphore_appel a = { SEMA_CREE, 0, 0, 0, 0, &sem };
    int ok = A(SYS_semaphore, &a) == KERN_SUCCESS && sem;
    a = (struct semaphore_appel){ SEMA_ATTEND, sem, 0, 0, 50000000, 0 };
    ok &= A(SYS_semaphore, &a) == KERN_OPERATION_TIMED_OUT;
    if (!fork()) { struct semaphore_appel s = { SEMA_SIGNALE, sem, 0, 0, 0, 0 }; dort(5); A(SYS_semaphore, &s); quitte(0); }
    a.delai = SEMA_SANS_DELAI;
    ok &= A(SYS_semaphore, &a) == KERN_SUCCESS;
    fin_de();
    int p = fork();
    if (!p) { struct semaphore_appel s = { SEMA_ATTEND, sem, 0, 0, SEMA_SANS_DELAI, 0 }; quitte((int)A(SYS_semaphore, &s)); }
    dort(5);
    a.op = SEMA_DETRUIT;
    ok &= A(SYS_semaphore, &a) == KERN_SUCCESS && fin_de() == KERN_TERMINATED;
    VERIF("semaphores", ok);

    static struct { mach_msg_header_t h; char texte[16]; } msg, rep;
    mach_port_t port = (mach_port_t)A(SYS_mach_port, MACH_OP_ALLOUE, 0, 0);
    ok = (int)port > 0 && !A(SYS_mach_port, MACH_OP_INSCRIT, port, "essai.serveur");
    if (!fork()) {
        mach_port_t d = (mach_port_t)A(SYS_mach_port, MACH_OP_CHERCHE, 0, "essai.serveur");
        msg.h.msgh_remote_port = d;
        strlcpy(msg.texte, "salut mach", sizeof msg.texte);
        struct mach_msg_appel m = { &msg.h, MACH_SEND_MSG, sizeof msg, 0, 0, 0 };
        quitte(A(SYS_mach_msg, &m) == MACH_MSG_SUCCESS ? 0 : 1);
    }
    struct mach_msg_appel r = { &rep.h, MACH_RCV_MSG | MACH_RCV_TIMEOUT, 0, sizeof rep, port, 2000 };
    ok &= A(SYS_mach_msg, &r) == MACH_MSG_SUCCESS && !strcmp(rep.texte, "salut mach") && fin_de() == 0;
    r.timeout = 20;
    ok &= A(SYS_mach_msg, &r) == MACH_RCV_TIMED_OUT;
    VERIF("mach_msg", ok);

    int i = 0, vus = 0;
    struct mach_objet o;
    while (A(SYS_mach_objet, &i, &o) == KERN_SUCCESS) vus += o.genre == OBJET_PORT && !strcmp(o.inscrit, "essai.serveur");
    VERIF("inventaire", vus == 1 && !A(SYS_mach_port, MACH_OP_DETRUIT, port, 0));

    struct task_basic_info ti;
    struct region_info ri = { 0, 0, 0, 0, 0 };
    int regions = 0, pile = 0;
    while (A(SYS_mach_task, TACHE_REGION, MACH_TASK_SOI, &ri) == KERN_SUCCESS) {
        regions++; pile |= ri.genre == VM_GENRE_PILE;
        ri.adresse += ri.taille;
    }
    VERIF("task_info", A(SYS_mach_task, TACHE_INFO, MACH_TASK_SOI, &ti) == KERN_SUCCESS && ti.resident_size > 0
          && ti.virtual_size >= ti.resident_size && regions >= 2 && pile);

    struct sysctl_val v = { "kern.ipc.mach_ports", "" };
    VERIF("mib", !A(SYS_mib, &v, -1) && !strcmp(v.val, "32"));
}

static void ajouts(void)
{
    unsigned char a[32] = { 0 }, b[32] = { 0 };
    VERIF("getrandom", A(SYS_getrandom, a, 32) == 32 && A(SYS_getrandom, b, 32) == 32 && memcmp(a, b, 32));
    int kq = (int)A(SYS_kqueue), t[2];
    pipe(t);
    struct kevent ch = { (unsigned long)t[0], EVFILT_READ, EV_ADD, 42 }, ev[2];
    int ok = kq >= 0 && !A(SYS_kevent, kq, &ch, 1, 0, 0);
    if (!fork()) { dort(5); ecrit(t[1], "x", 1); quitte(0); }
    ok &= A(SYS_kevent, kq, 0, 0, ev, 2) == 1 && ev[0].udata == 42 && ev[0].filter == EVFILT_READ;
    fin_de();
    char c;
    lit(t[0], &c, 1);
    long d = tics();
    ok &= A(SYS_kevent, kq, 0, 0, ev, 2) == 0 && tics() - d >= 200;     /* delai de 2 s */
    VERIF("kqueue", ok);
    ferme(t[0]); ferme(t[1]); ferme(kq);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    evenements();
    memoire();
    fichiers();
    processus();
    mach();
    ajouts();
    printf("compat : fini\n");
    return 0;
}
