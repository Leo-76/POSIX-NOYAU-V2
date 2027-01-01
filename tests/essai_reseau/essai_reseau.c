/* essais des prises : AF_UNIX, boucle locale, descripteurs passes, adresses et noms */
#include <libc.h>
#include <posix.h>
#include <netdb.h>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <fcntl.h>
#include <pthread.h>
#include <reseau_dev.h>

static int fautes, nombre;
#define V(c) do { nombre++; if (!(c)) { printf("ECHEC essai_reseau ligne %d (errno %d)\n", __LINE__, errno); fautes++; } } while (0)
#define ERREUR(appel, e) V((appel) == -1 && errno == (e))
static volatile int sigpipe;
static void note(int s) { sigpipe++; }

/* ces essais supposent la pile IP eteinte : elle l'est le temps du programme, puis remise (root) */
static struct reseau_ip avant;
static int carte = -1;
static void remet(void) { syscall(SYS_ioctl, carte, RESEAU_POSE_IP, (long)&avant); }
static void eteint(void)
{
    struct reseau_ip aucune = { 0 };
    carte = open("/dev/reseau", O_RDONLY | O_CLOEXEC);
    if (carte < 0 || syscall(SYS_ioctl, carte, RESEAU_LIT_IP, (long)&avant) || !avant.adresse) return;
    if (!syscall(SYS_ioctl, carte, RESEAU_POSE_IP, (long)&aucune)) atexit(remet);
}
#define CHEMIN "/tmp/essai.sock"

static struct sockaddr_un unix_(const char *c) { struct sockaddr_un a = { .sun_family = AF_UNIX }; strncpy(a.sun_path, c, sizeof a.sun_path - 1); return a; }
static struct sockaddr_in local(int port) { struct sockaddr_in a = { .sin_family = AF_INET }; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); return a; }
#define SA(a) (struct sockaddr *)&(a), sizeof(a)

static void paires(void)
{
    int p[2], v;
    socklen_t n = sizeof v;
    char b[64];
    struct stat st;
    V(socketpair(AF_UNIX, SOCK_STREAM, 0, p) == 0);
    V(fstat(p[0], &st) == 0 && S_ISSOCK(st.st_mode));
    V(write(p[0], "bonjour", 7) == 7 && recv(p[1], b, 3, MSG_PEEK) == 3 && read(p[1], b, sizeof b) == 7 && !memcmp(b, "bonjour", 7));
    ERREUR(recv(p[1], b, 4, MSG_DONTWAIT), EAGAIN);
    ERREUR(lseek(p[0], 0, SEEK_SET), ESPIPE);
    ERREUR(send(p[0], "x", 1, MSG_OOB), EOPNOTSUPP);
    V(sockatmark(p[0]) == 0);
    struct pollfd f = { p[1], POLLIN | POLLOUT, 0 };
    V(poll(&f, 1, 0) == 1 && f.revents == POLLOUT);
    struct iovec iv[2] = { { "ab", 2 }, { "cde", 3 } };
    V(writev(p[0], iv, 2) == 5 && read(p[1], b, sizeof b) == 5 && !memcmp(b, "abcde", 5));
    V(shutdown(p[0], SHUT_WR) == 0 && read(p[1], b, sizeof b) == 0 && write(p[1], "r", 1) == 1 && read(p[0], b, 1) == 1);
    ERREUR(send(p[0], "x", 1, MSG_NOSIGNAL), EPIPE);
    close(p[0]);
    ERREUR(write(p[1], "x", 1), EPIPE);
    V(sigpipe == 1);
    close(p[1]);
    V(socketpair(AF_UNIX, SOCK_DGRAM, 0, p) == 0);
    V(write(p[0], "un", 2) == 2 && write(p[0], "deux", 4) == 4 && read(p[1], b, sizeof b) == 2 && recv(p[1], b, 2, MSG_TRUNC) == 4);
    V(getsockopt(p[0], SOL_SOCKET, SO_TYPE, &v, &n) == 0 && v == SOCK_DGRAM);
    close(p[0]); close(p[1]);
    V(socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, p) == 0);
    V((fcntl(p[0], F_GETFL, 0) & O_NONBLOCK) && fcntl(p[0], F_GETFD, 0) == FD_CLOEXEC);
    V(send(p[0], "paquet", 6, 0) == 6 && send(p[0], "autre", 5, 0) == 5);
    struct iovec r = { b, 3 };
    struct msghdr m = { .msg_iov = &r, .msg_iovlen = 1 };
    V(recvmsg(p[1], &m, 0) == 3 && (m.msg_flags & MSG_TRUNC) && (m.msg_flags & MSG_EOR) && recv(p[1], b, sizeof b, 0) == 5);
    close(p[0]); close(p[1]);
    ERREUR(socketpair(AF_INET, SOCK_STREAM, 0, p), EOPNOTSUPP);
    ERREUR(socket(99, SOCK_STREAM, 0), EAFNOSUPPORT);
    ERREUR(socket(AF_INET, SOCK_RAW, 0), EPROTOTYPE);
    ERREUR(socket(AF_INET, SOCK_STREAM, IPPROTO_UDP), EPROTONOSUPPORT);
    ERREUR(recv(0, b, 1, 0), ENOTSOCK);
}

/* un descripteur de tube passe d'un processus a l'autre */
static void droits(void)
{
    int p[2], t[2];
    char b[16], c = 'x';
    union { char o[CMSG_SPACE(sizeof(int))]; struct cmsghdr c; } u = { { 0 } };
    struct iovec iv = { &c, 1 };
    struct msghdr m = { .msg_iov = &iv, .msg_iovlen = 1, .msg_control = u.o, .msg_controllen = sizeof u.o };
    V(socketpair(AF_UNIX, SOCK_STREAM, 0, p) == 0 && pipe(t) == 0);
    pid_t f = fork();
    if (!f) {
        struct cmsghdr *h = CMSG_FIRSTHDR(&m);
        h->cmsg_level = SOL_SOCKET; h->cmsg_type = SCM_RIGHTS; h->cmsg_len = CMSG_LEN(sizeof(int));
        memcpy(CMSG_DATA(h), &t[1], sizeof(int));
        _exit(sendmsg(p[0], &m, 0) != 1);
    }
    int st, fd = -1;
    waitpid(f, &st, 0);
    close(t[1]);
    V(st == 0 && recvmsg(p[1], &m, 0) == 1 && m.msg_controllen == CMSG_LEN(sizeof(int)));
    struct cmsghdr *h = CMSG_FIRSTHDR(&m);
    V(h && h->cmsg_type == SCM_RIGHTS);
    if (h) memcpy(&fd, CMSG_DATA(h), sizeof fd);
    V(write(fd, "recu", 4) == 4 && read(t[0], b, sizeof b) == 4);
    close(fd);
    V(read(t[0], b, sizeof b) == 0);                     /* plus aucun ecrivain : rien n'a fui */
    close(t[0]); close(p[0]); close(p[1]);
}

static void unix_nomme(void)
{
    struct sockaddr_un a = unix_(CHEMIN), x;
    socklen_t n = sizeof x;
    char b[32];
    struct stat st;
    unlink(CHEMIN);
    int s = socket(AF_UNIX, SOCK_STREAM, 0), c = socket(AF_UNIX, SOCK_STREAM, 0);
    ERREUR(connect(c, SA(a)), ENOENT);
    ERREUR(listen(s, 1), EDESTADDRREQ);
    V(bind(s, SA(a)) == 0 && stat(CHEMIN, &st) == 0 && S_ISSOCK(st.st_mode));
    ERREUR(open(CHEMIN, O_RDONLY), ENXIO);
    int s2 = socket(AF_UNIX, SOCK_STREAM, 0);
    ERREUR(bind(s2, SA(a)), EADDRINUSE);
    close(s2);
    ERREUR(connect(c, SA(a)), ECONNREFUSED);                  /* pas encore a l'ecoute */
    ERREUR(accept(s, NULL, NULL), EINVAL);
    V(listen(s, 1) == 0);
    pid_t f = fork();
    if (!f) {
        close(s);
        if (connect(c, SA(a)) || write(c, "du fils", 7) != 7 || read(c, b, sizeof b) != 2) _exit(1);
        _exit(0);
    }
    int d = accept(s, (struct sockaddr *)&x, &n), st2;
    V(d >= 0 && x.sun_family == AF_UNIX);
    V(recv(d, b, 7, MSG_WAITALL) == 7 && !memcmp(b, "du fils", 7) && write(d, "ok", 2) == 2);
    V(waitpid(f, &st2, 0) == f && st2 == 0);
    ERREUR(recv(d, b, sizeof b, MSG_DONTWAIT), EAGAIN);      /* le pere garde aussi l'autre bout */
    close(c);
    V(read(d, b, sizeof b) == 0);
    n = sizeof x;
    V(getsockname(d, (struct sockaddr *)&x, &n) == 0 && !strcmp(x.sun_path, CHEMIN));
    close(d);
    V(fcntl(s, F_SETFL, O_NONBLOCK) == 0);
    ERREUR(accept(s, NULL, NULL), EAGAIN);
    close(s);
    c = socket(AF_UNIX, SOCK_STREAM, 0);
    ERREUR(connect(c, SA(a)), ECONNREFUSED);                  /* le fichier reste, la prise non */
    close(c);
    unlink(CHEMIN);
    /* datagrammes : l'adresse de l'emetteur permet de repondre */
    struct sockaddr_un a1 = unix_("/tmp/essai.d1"), a2 = unix_("/tmp/essai.d2");
    unlink(a1.sun_path); unlink(a2.sun_path);
    int d1 = socket(AF_UNIX, SOCK_DGRAM, 0), d2 = socket(AF_UNIX, SOCK_DGRAM, 0);
    V(bind(d1, SA(a1)) == 0 && bind(d2, SA(a2)) == 0);
    V(sendto(d1, "salut", 5, 0, SA(a2)) == 5);
    n = sizeof x;
    V(recvfrom(d2, b, sizeof b, 0, (struct sockaddr *)&x, &n) == 5 && !strcmp(x.sun_path, a1.sun_path));
    V(sendto(d2, "re", 2, 0, (struct sockaddr *)&x, n) == 2 && recv(d1, b, sizeof b, 0) == 2);
    ERREUR(send(d1, "x", 1, 0), EDESTADDRREQ);
    close(d1); close(d2); unlink(a1.sun_path); unlink(a2.sun_path);
}

static void *serveur_echo(void *arg)
{
    int s = (int)(long)arg, d = accept(s, NULL, NULL);
    char b[4096];
    ssize_t k;
    long total = 0;
    while ((k = read(d, b, sizeof b)) > 0) { total += k; if (write(d, b, k) != k) break; }
    close(d);
    return (void *)total;
}
static void boucle_locale(void)
{
    struct sockaddr_in a = local(0), x;
    socklen_t n = sizeof x;
    int un = 1, v;
    char b[64];
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    V(setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &un, sizeof un) == 0 && bind(s, SA(a)) == 0 && listen(s, 4) == 0);
    V(getsockname(s, (struct sockaddr *)&x, &n) == 0 && ntohs(x.sin_port) >= 49152);
    n = sizeof v;
    V(getsockopt(s, SOL_SOCKET, SO_ACCEPTCONN, &v, &n) == 0 && v == 1);
    struct pollfd f = { s, POLLIN, 0 };
    V(poll(&f, 1, 0) == 0);
    pthread_t fil;
    pthread_create(&fil, NULL, serveur_echo, (void *)(long)s);
    int c = socket(AF_INET, SOCK_STREAM, 0);
    V(connect(c, SA(x)) == 0);
    V(setsockopt(c, IPPROTO_TCP, TCP_NODELAY, &un, sizeof un) == 0);
    struct sockaddr_in y;
    n = sizeof y;
    V(getpeername(c, (struct sockaddr *)&y, &n) == 0 && y.sin_port == x.sin_port);
    ERREUR(connect(c, SA(x)), EISCONN);
    /* plus que la file de reception : l'emetteur doit attendre le lecteur */
    static char gros[100000], retour[100000];
    for (int i = 0; i < 100000; i++) gros[i] = i * 7 + i / 251;
    int envoye = 0, recu = 0;
    while (recu < 100000) {
        if (envoye < 100000) { int k = 100000 - envoye; envoye += send(c, gros + envoye, k > 8000 ? 8000 : k, 0); }
        ssize_t k = recv(c, retour + recu, 100000 - recu, envoye < 100000 ? MSG_DONTWAIT : 0);
        if (k > 0) recu += k; else if (k < 0 && errno != EAGAIN) break;
    }
    V(recu == 100000 && !memcmp(gros, retour, 100000));
    void *total;
    V(shutdown(c, SHUT_WR) == 0 && pthread_join(fil, &total) == 0 && (long)total == 100000 && read(c, b, 1) == 0);
    close(c); close(s);
    c = socket(AF_INET, SOCK_STREAM, 0);
    ERREUR(connect(c, SA(x)), ECONNREFUSED);
    struct sockaddr_in loin = x;
    inet_pton(AF_INET, "192.0.2.1", &loin.sin_addr);
    ERREUR(connect(c, SA(loin)), ENETUNREACH);
    ERREUR(bind(c, SA(loin)), EADDRNOTAVAIL);
    ERREUR(recv(c, b, 1, 0), ENOTCONN);
    close(c);
    /* un correspondant qui ferme sans tout lire */
    s = socket(AF_INET, SOCK_STREAM, 0); a = local(5000);
    V(bind(s, SA(a)) == 0 && listen(s, 1) == 0);
    c = socket(AF_INET, SOCK_STREAM, 0);
    V(connect(c, SA(a)) == 0 && write(c, "perdu", 5) == 5);
    int d = accept(s, NULL, NULL);
    close(d);
    ERREUR(read(c, b, 1), ECONNRESET);
    close(c);
    struct timeval t = { 0, 200000 };
    V(setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t) == 0);
    ERREUR(accept(s, NULL, NULL), EAGAIN);
    close(s);
    /* datagrammes */
    int u = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP), w = socket(AF_INET, SOCK_DGRAM, 0);
    a = local(5001);
    V(bind(u, SA(a)) == 0 && sendto(w, "udp", 3, 0, SA(a)) == 3);
    n = sizeof y;
    V(recvfrom(u, b, sizeof b, 0, (struct sockaddr *)&y, &n) == 3 && y.sin_addr.s_addr == htonl(INADDR_LOOPBACK) && ntohs(y.sin_port) >= 49152);
    V(sendto(u, "rep", 3, 0, (struct sockaddr *)&y, n) == 3 && recv(w, b, sizeof b, 0) == 3);
    V(connect(w, SA(a)) == 0 && send(w, "c", 1, 0) == 1 && recv(u, b, sizeof b, 0) == 1);
    V(setsockopt(u, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t) == 0);
    ERREUR(recv(u, b, sizeof b, 0), EAGAIN);
    fd_set l;
    FD_ZERO(&l); FD_SET(u, &l);
    struct timeval z = { 0, 0 };
    V(select(u + 1, &l, NULL, NULL, &z) == 0 && send(w, "s", 1, 0) == 1);
    FD_SET(u, &l);
    V(select(u + 1, &l, NULL, NULL, &z) == 1);
    close(u); close(w);
}

static void adresses(void)
{
    unsigned char o[16];
    char b[64], h[64], s[32];
    static const char *const v6[][2] = { { "::1", "::1" }, { "2001:DB8:0:0:0:0:2:1", "2001:db8::2:1" }, { "::", "::" }, { "1:0:0:2:0:0:0:3", "1:0:0:2::3" }, { "::ffff:10.1.2.3", "::ffff:10.1.2.3" } };
    for (int i = 0; i < 5; i++) V(inet_pton(AF_INET6, v6[i][0], o) == 1 && !strcmp(inet_ntop(AF_INET6, o, b, sizeof b), v6[i][1]));
    V(inet_pton(AF_INET6, "1::2::3", o) == 0 && inet_pton(AF_INET6, "1:2:3", o) == 0 && inet_pton(AF_INET, "1.2.3", o) == 0 && inet_pton(AF_INET, "256.1.1.1", o) == 0);
    V(inet_addr("127.1") == htonl(INADDR_LOOPBACK) && inet_addr("x") == INADDR_NONE && htons(0x1234) == 0x3412 && ntohl(htonl(5)) == 5);
    struct in_addr ia = { htonl(0x0a000001) };
    V(!strcmp(inet_ntoa(ia), "10.0.0.1"));
    ERREUR(inet_pton(7, "1", o), EAFNOSUPPORT);
    struct addrinfo v = { .ai_socktype = SOCK_STREAM, .ai_flags = AI_CANONNAME }, *r = NULL;
    V(getaddrinfo("localhost", "http", &v, &r) == 0 && r && r->ai_family == AF_INET && r->ai_next && r->ai_next->ai_family == AF_INET6 && !r->ai_next->ai_next && !strcmp(r->ai_canonname, "localhost"));
    if (r) {
        V(getnameinfo(r->ai_addr, r->ai_addrlen, h, sizeof h, s, sizeof s, 0) == 0 && !strcmp(h, "localhost") && !strcmp(s, "http"));
        V(getnameinfo(r->ai_addr, r->ai_addrlen, h, sizeof h, s, sizeof s, NI_NUMERICHOST | NI_NUMERICSERV) == 0 && !strcmp(h, "127.0.0.1") && !strcmp(s, "80"));
        V(getnameinfo(r->ai_addr, r->ai_addrlen, h, 3, NULL, 0, 0) == EAI_OVERFLOW);
        freeaddrinfo(r);
    }
    V(getaddrinfo(NULL, "80", NULL, &r) == 0 && r && r->ai_next && r->ai_socktype == SOCK_STREAM);
    freeaddrinfo(r);
    V(getaddrinfo("inconnu.exemple", NULL, NULL, &r) == EAI_NONAME && getaddrinfo(NULL, "rien", NULL, &r) == EAI_SERVICE && *gai_strerror(EAI_NONAME));
    struct servent *se = getservbyname("smtp", "tcp");
    V(se && ntohs(se->s_port) == 25 && getservbyname("mail", NULL) && !getservbyname("smtp", "udp"));
    V((se = getservbyport(htons(53), "udp")) && !strcmp(se->s_name, "domain"));
    struct protoent *pr = getprotobyname("TCP");
    V(pr && pr->p_proto == 6 && getprotobynumber(17) && !strcmp(getprotobynumber(17)->p_name, "udp"));
    struct netent *ne = getnetbyname("loopback");
    V(ne && ne->n_net == 127 && getnetbyaddr(127, AF_INET));
    sethostent(1);
    struct hostent *he = gethostent();
    V(he && !strcmp(he->h_name, "localhost") && gethostent() && !gethostent());
    endhostent();
    V(if_nametoindex("lo") == 1 && if_indextoname(1, b) && !if_nametoindex("eth0"));
    struct if_nameindex *t = if_nameindex();
    V(t && t[0].if_index == 1 && !t[1].if_index);
    if_freenameindex(t);
}

int main(void)
{
    alarm(60);
    signal(SIGPIPE, note);
    eteint();
    paires();
    droits();
    unix_nomme();
    boucle_locale();
    adresses();
    printf("essai_reseau : %d/%d\n", nombre - fautes, nombre);
    return fautes != 0;
}
