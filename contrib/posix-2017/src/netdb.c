/* <netdb.h> and <net/if.h>: the /etc databases, getaddrinfo/getnameinfo with a small DNS client. */
#include <arpa/inet.h>
#include <errno.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <unistd.h>

/* ---- line-oriented database files ---- */
typedef struct { FILE *f; int stay; char line[2048]; char *field[40]; int n; } Db;
static int db_next(Db *d, const char *path) {
    if (!d->f && !(d->f = fopen(path, "re"))) return 0;
    while (fgets(d->line, sizeof d->line, d->f)) {
        d->line[strcspn(d->line, "#\n")] = 0;
        d->n = 0;
        for (char *save, *t = strtok_r(d->line, " \t\r", &save); t && d->n < 39; t = strtok_r(NULL, " \t\r", &save)) d->field[d->n++] = t;
        d->field[d->n] = NULL;
        if (d->n >= 2) return 1;
    }
    return 0;
}
static void db_set(Db *d, int stay) { d->stay = stay; if (d->f) rewind(d->f); }
static void db_end(Db *d) { if (d->f) fclose(d->f); d->f = NULL; d->stay = 0; }
static void db_done(Db *d) { if (!d->stay) db_end(d); }
static int names_match(const char *name, const char *official, char **aliases, int fold) {
    int (*cmp)(const char *, const char *) = fold ? strcasecmp : strcmp;
    if (!cmp(name, official)) return 1;
    for (; *aliases; aliases++) if (!cmp(name, *aliases)) return 1;
    return 0;
}

/* hosts */
static Db hosts_db;
static struct hostent host_entry;
static unsigned char host_addr[16];
static char *host_addrs[2];
struct hostent *gethostent(void) {
    while (db_next(&hosts_db, "/etc/hosts")) {
        int family = strchr(hosts_db.field[0], ':') ? AF_INET6 : AF_INET;
        if (inet_pton(family, hosts_db.field[0], host_addr) != 1) continue;
        host_addrs[0] = (char *)host_addr;
        host_entry = (struct hostent){hosts_db.field[1], hosts_db.field + 2, family, family == AF_INET ? 4 : 16, host_addrs};
        return &host_entry;
    }
    return NULL;
}
void sethostent(int stay) { db_set(&hosts_db, stay); }
void endhostent(void) { db_end(&hosts_db); }

/* networks */
static Db net_db;
static struct netent net_entry;
struct netent *getnetent(void) {
    while (db_next(&net_db, "/etc/networks")) {
        char full[64];
        int dots = 0;
        for (const char *p = net_db.field[1]; *p; p++) dots += *p == '.';
        snprintf(full, sizeof full, "%s%s", net_db.field[1], dots == 0 ? ".0.0.0" : dots == 1 ? ".0.0" : dots == 2 ? ".0" : "");
        struct in_addr a;
        if (inet_pton(AF_INET, full, &a) != 1) continue;
        net_entry = (struct netent){net_db.field[0], net_db.field + 2, AF_INET, ntohl(a.s_addr)};
        return &net_entry;
    }
    return NULL;
}
void setnetent(int stay) { db_set(&net_db, stay); }
void endnetent(void) { db_end(&net_db); }
struct netent *getnetbyname(const char *name) {
    db_set(&net_db, net_db.stay);
    struct netent *e;
    while ((e = getnetent())) if (names_match(name, e->n_name, e->n_aliases, 1)) break;
    db_done(&net_db);
    return e;
}
struct netent *getnetbyaddr(uint32_t net, int type) {
    db_set(&net_db, net_db.stay);
    struct netent *e;
    while ((e = getnetent())) if (e->n_addrtype == type && e->n_net == net) break;
    db_done(&net_db);
    return e;
}

/* protocols */
static Db proto_db;
static struct protoent proto_entry;
struct protoent *getprotoent(void) {
    if (!db_next(&proto_db, "/etc/protocols")) return NULL;
    proto_entry = (struct protoent){proto_db.field[0], proto_db.field + 2, atoi(proto_db.field[1])};
    return &proto_entry;
}
void setprotoent(int stay) { db_set(&proto_db, stay); }
void endprotoent(void) { db_end(&proto_db); }
struct protoent *getprotobyname(const char *name) {
    db_set(&proto_db, proto_db.stay);
    struct protoent *e;
    while ((e = getprotoent())) if (names_match(name, e->p_name, e->p_aliases, 0)) break;
    db_done(&proto_db);
    return e;
}
struct protoent *getprotobynumber(int number) {
    db_set(&proto_db, proto_db.stay);
    struct protoent *e;
    while ((e = getprotoent())) if (e->p_proto == number) break;
    db_done(&proto_db);
    return e;
}

/* services */
static Db serv_db;
static struct servent serv_entry;
struct servent *getservent(void) {
    while (db_next(&serv_db, "/etc/services")) {
        char *slash = strchr(serv_db.field[1], '/');
        if (!slash) continue;
        *slash = 0;
        serv_entry = (struct servent){serv_db.field[0], serv_db.field + 2, htons((uint16_t)atoi(serv_db.field[1])), slash + 1};
        return &serv_entry;
    }
    return NULL;
}
void setservent(int stay) { db_set(&serv_db, stay); }
void endservent(void) { db_end(&serv_db); }
struct servent *getservbyname(const char *name, const char *proto) {
    db_set(&serv_db, serv_db.stay);
    struct servent *e;
    while ((e = getservent())) if ((!proto || !strcmp(proto, e->s_proto)) && names_match(name, e->s_name, e->s_aliases, 0)) break;
    db_done(&serv_db);
    return e;
}
struct servent *getservbyport(int port, const char *proto) {
    db_set(&serv_db, serv_db.stay);
    struct servent *e;
    while ((e = getservent())) if ((!proto || !strcmp(proto, e->s_proto)) && e->s_port == port) break;
    db_done(&serv_db);
    return e;
}

/* ---- DNS ---- */
typedef struct { int family; unsigned char addr[16]; uint32_t scope; } Addr;
typedef struct { Addr a[32]; int n; char canon[256]; } Answer;

static int dns_name(const unsigned char *msg, int len, int at, char *out, size_t cap) {
    int end = -1, jumps = 0;
    size_t o = 0;
    while (at < len) {
        int c = msg[at];
        if (!c) { if (end < 0) end = at + 1; if (cap) out[o ? o - 1 : 0] = 0; return end; }
        if ((c & 0xc0) == 0xc0) {
            if (at + 1 >= len || ++jumps > 20) return -1;
            if (end < 0) end = at + 2;
            at = (c & 0x3f) << 8 | msg[at + 1];
            continue;
        }
        if (c > 63 || at + 1 + c >= len || o + (size_t)c + 2 > cap) return -1;
        memcpy(out + o, msg + at + 1, (size_t)c); o += (size_t)c; out[o++] = '.';
        at += c + 1;
    }
    return -1;
}
static int dns_query_packet(unsigned char *p, const char *name, int type, uint16_t id) {
    memset(p, 0, 12);
    p[0] = (unsigned char)(id >> 8); p[1] = (unsigned char)id; p[2] = 1; p[5] = 1;    /* recursion desired, one question */
    int at = 12;
    while (*name) {
        size_t l = strcspn(name, ".");
        if (!l || l > 63 || at + (int)l + 6 > 500) return -1;
        p[at++] = (unsigned char)l; memcpy(p + at, name, l); at += (int)l;
        name += l; if (*name == '.') name++;
    }
    p[at++] = 0; p[at++] = (unsigned char)(type >> 8); p[at++] = (unsigned char)type; p[at++] = 0; p[at++] = 1;
    return at;
}
static int nameservers(struct sockaddr_storage *out, socklen_t *lens, int max) {
    FILE *f = fopen("/etc/resolv.conf", "re");
    int n = 0;
    char line[256], addr[64];
    while (f && n < max && fgets(line, sizeof line, f)) {
        if (sscanf(line, " nameserver %63s", addr) != 1) continue;
        struct sockaddr_in *a = (void *)&out[n];
        struct sockaddr_in6 *b = (void *)&out[n];
        memset(&out[n], 0, sizeof out[n]);
        if (inet_pton(AF_INET, addr, &a->sin_addr) == 1) a->sin_family = AF_INET, a->sin_port = htons(53), lens[n++] = sizeof *a;
        else if (inet_pton(AF_INET6, addr, &b->sin6_addr) == 1) b->sin6_family = AF_INET6, b->sin6_port = htons(53), lens[n++] = sizeof *b;
    }
    if (f) fclose(f);
    if (!n) {
        struct sockaddr_in *a = (void *)&out[0];
        memset(&out[0], 0, sizeof out[0]);
        a->sin_family = AF_INET; a->sin_port = htons(53); a->sin_addr.s_addr = htonl(INADDR_LOOPBACK); lens[n++] = sizeof *a;
    }
    return n;
}
/* send one question; returns the response length or -1 (no server answered) */
static int dns_ask(const char *name, int type, unsigned char *reply, int cap) {
    struct sockaddr_storage ns[3];
    socklen_t lens[3];
    int count = nameservers(ns, lens, 3);
    unsigned char q[512];
    uint16_t id;
    if (getrandom(&id, sizeof id, 0) != sizeof id) id = (uint16_t)getpid();
    int qlen = dns_query_packet(q, name, type, id);
    if (qlen < 0) return -1;
    for (int attempt = 0; attempt < 2; attempt++)
        for (int i = 0; i < count; i++) {
            int s = socket(ns[i].ss_family, SOCK_DGRAM | SOCK_CLOEXEC, 0);
            if (s < 0) continue;
            if (connect(s, (void *)&ns[i], lens[i]) || send(s, q, (size_t)qlen, 0) != qlen) { close(s); continue; }
            struct pollfd p = {s, POLLIN, 0};
            if (poll(&p, 1, 2500) > 0) {
                ssize_t r = recv(s, reply, (size_t)cap, 0);
                if (r >= 12 && !memcmp(reply, q, 2) && (reply[2] & 0x80)) { close(s); return (int)r; }
            }
            close(s);
        }
    return -1;
}
/* 0, EAI_NONAME, EAI_NODATA-like (0 records) or EAI_AGAIN */
static int dns_lookup(const char *name, int type, Answer *ans, char *ptr, size_t ptrcap) {
    unsigned char r[1500];
    int len = dns_ask(name, type, r, sizeof r);
    if (len < 0) return EAI_AGAIN;
    int rcode = r[3] & 15;
    if (rcode == 3) return EAI_NONAME;
    if (rcode) return rcode == 2 ? EAI_AGAIN : EAI_FAIL;
    int qd = r[4] << 8 | r[5], an = r[6] << 8 | r[7], at = 12;
    char owner[256];
    while (qd-- > 0) { at = dns_name(r, len, at, owner, sizeof owner); if (at < 0) return EAI_FAIL; at += 4; }
    while (an-- > 0) {
        at = dns_name(r, len, at, owner, sizeof owner);
        if (at < 0 || at + 10 > len) break;
        int rt = r[at] << 8 | r[at + 1], rd = r[at + 8] << 8 | r[at + 9];
        at += 10;
        if (at + rd > len) break;
        if (ans && ((rt == 1 && rd == 4) || (rt == 28 && rd == 16)) && ans->n < 32) {
            ans->a[ans->n] = (Addr){rt == 1 ? AF_INET : AF_INET6, {0}, 0};
            memcpy(ans->a[ans->n++].addr, r + at, (size_t)rd);
            if (!ans->canon[0]) snprintf(ans->canon, sizeof ans->canon, "%s", owner);
        }
        if (ptr && rt == 12 && dns_name(r, len, at, ptr, ptrcap) >= 0) return 0;
        at += rd;
    }
    return ptr ? EAI_NONAME : 0;
}

/* ---- getaddrinfo ---- */
const char *gai_strerror(int code) {
    switch (code) {
    case 0: return "Success";
    case EAI_BADFLAGS: return "Bad value for ai_flags";
    case EAI_NONAME: return "Name or service not known";
    case EAI_AGAIN: return "Temporary failure in name resolution";
    case EAI_FAIL: return "Non-recoverable failure in name resolution";
    case EAI_FAMILY: return "ai_family not supported";
    case EAI_SOCKTYPE: return "ai_socktype not supported";
    case EAI_SERVICE: return "Servname not supported for ai_socktype";
    case EAI_MEMORY: return "Memory allocation failure";
    case EAI_SYSTEM: return "System error";
    case EAI_OVERFLOW: return "Argument buffer overflow";
    default: return "Unknown error";
    }
}
void freeaddrinfo(struct addrinfo *a) {
    while (a) { struct addrinfo *n = a->ai_next; free(a->ai_canonname); free(a); a = n; }
}
static int resolve(const char *node, int family, int flags, Answer *ans) {
    if (!node) {
        int passive = flags & AI_PASSIVE;
        if (family != AF_INET6) { Addr a = {AF_INET, {0}, 0}; if (!passive) a.addr[0] = 127, a.addr[3] = 1; ans->a[ans->n++] = a; }
        if (family != AF_INET) { Addr a = {AF_INET6, {0}, 0}; if (!passive) a.addr[15] = 1; ans->a[ans->n++] = a; }
        return 0;
    }
    snprintf(ans->canon, sizeof ans->canon, "%s", node);
    Addr a = {0, {0}, 0};
    if (inet_aton(node, (struct in_addr *)a.addr) && family != AF_INET6) { a.family = AF_INET; ans->a[ans->n++] = a; return 0; }
    char copy[256];
    const char *percent = strchr(node, '%');
    snprintf(copy, sizeof copy, "%.*s", percent ? (int)(percent - node) : 255, node);
    if (inet_pton(AF_INET6, copy, a.addr) == 1) {
        if (family == AF_INET) return EAI_FAMILY;
        a.family = AF_INET6;
        if (percent && !(a.scope = if_nametoindex(percent + 1))) a.scope = (uint32_t)strtoul(percent + 1, NULL, 10);
        ans->a[ans->n++] = a;
        return 0;
    }
    if (flags & AI_NUMERICHOST) return EAI_NONAME;
    ans->canon[0] = 0;
    Db db = {0};
    while (ans->n < 32 && db_next(&db, "/etc/hosts")) {
        int hit = 0;
        for (int i = 1; i < db.n; i++) hit |= !strcasecmp(db.field[i], node);
        if (!hit) continue;
        Addr h = {strchr(db.field[0], ':') ? AF_INET6 : AF_INET, {0}, 0};
        if (family != AF_UNSPEC && h.family != family) continue;
        if (inet_pton(h.family, db.field[0], h.addr) != 1) continue;
        ans->a[ans->n++] = h;
        if (!ans->canon[0]) snprintf(ans->canon, sizeof ans->canon, "%s", db.field[1]);
    }
    db_end(&db);
    if (ans->n) return 0;
    int e4 = EAI_NONAME, e6 = EAI_NONAME;
    if (family != AF_INET6) e4 = dns_lookup(node, 1, ans, NULL, 0);
    if (family != AF_INET) e6 = dns_lookup(node, 28, ans, NULL, 0);
    if (ans->n) return 0;
    return e4 == EAI_AGAIN || e6 == EAI_AGAIN ? EAI_AGAIN : EAI_NONAME;
}
int getaddrinfo(const char *restrict node, const char *restrict service, const struct addrinfo *restrict hints, struct addrinfo **restrict res) {
    struct addrinfo h = {0};
    if (hints) h = *hints; else h.ai_flags = AI_V4MAPPED | AI_ADDRCONFIG;
    if (!node && !service) return EAI_NONAME;
    if (h.ai_family != AF_UNSPEC && h.ai_family != AF_INET && h.ai_family != AF_INET6) return EAI_FAMILY;
    if ((h.ai_flags & AI_CANONNAME) && !node) return EAI_BADFLAGS;
    struct { int type, proto, port; } kinds[3];
    int nkinds = 0;
    static const int types[] = {SOCK_STREAM, SOCK_DGRAM, SOCK_RAW}, protos[] = {IPPROTO_TCP, IPPROTO_UDP, 0};
    long port = -1;
    if (service) {
        char *end;
        port = strtol(service, &end, 10);
        if (*end || end == service) port = -1;
        else if (port < 0 || port > 65535) return EAI_SERVICE;
        if (port < 0 && (h.ai_flags & AI_NUMERICSERV)) return EAI_NONAME;
    }
    for (int i = 0; i < 3; i++) {
        if (h.ai_socktype && h.ai_socktype != types[i]) continue;
        int proto = protos[i] ? protos[i] : h.ai_protocol;
        if (h.ai_protocol && proto != h.ai_protocol) continue;
        int p = port < 0 ? 0 : (int)port;
        if (service && port < 0) {
            if (types[i] == SOCK_RAW) continue;
            struct servent *s = getservbyname(service, types[i] == SOCK_STREAM ? "tcp" : "udp");
            if (!s) continue;
            p = ntohs((uint16_t)s->s_port);
        }
        kinds[nkinds].type = types[i]; kinds[nkinds].proto = proto; kinds[nkinds++].port = p;
    }
    if (!nkinds) return h.ai_socktype && h.ai_socktype != SOCK_STREAM && h.ai_socktype != SOCK_DGRAM && h.ai_socktype != SOCK_RAW ? EAI_SOCKTYPE : EAI_SERVICE;
    Answer ans = {0};
    int err = resolve(node, h.ai_family, h.ai_flags, &ans);
    if (err) return err;
    struct addrinfo *head = NULL, **tail = &head;
    for (int i = 0; i < ans.n; i++)
        for (int k = 0; k < nkinds; k++) {
            struct addrinfo *a = calloc(1, sizeof *a + sizeof(struct sockaddr_in6));
            if (!a) { freeaddrinfo(head); return EAI_MEMORY; }
            a->ai_family = ans.a[i].family; a->ai_socktype = kinds[k].type; a->ai_protocol = kinds[k].proto;
            a->ai_addr = (struct sockaddr *)(a + 1);
            if (a->ai_family == AF_INET) {
                struct sockaddr_in *s = (void *)a->ai_addr;
                s->sin_family = AF_INET; s->sin_port = htons((uint16_t)kinds[k].port); memcpy(&s->sin_addr, ans.a[i].addr, 4);
                a->ai_addrlen = sizeof *s;
            } else {
                struct sockaddr_in6 *s = (void *)a->ai_addr;
                s->sin6_family = AF_INET6; s->sin6_port = htons((uint16_t)kinds[k].port); memcpy(&s->sin6_addr, ans.a[i].addr, 16); s->sin6_scope_id = ans.a[i].scope;
                a->ai_addrlen = sizeof *s;
            }
            if (!head && (h.ai_flags & AI_CANONNAME)) a->ai_canonname = strdup(ans.canon[0] ? ans.canon : node);
            *tail = a; tail = &a->ai_next;
        }
    *res = head;
    return 0;
}

int getnameinfo(const struct sockaddr *restrict sa, socklen_t salen, char *restrict node, socklen_t nodelen,
                char *restrict service, socklen_t servicelen, int flags) {
    const void *addr;
    int port, family = sa->sa_family;
    if (family == AF_INET && salen >= sizeof(struct sockaddr_in)) { const struct sockaddr_in *s = (const void *)sa; addr = &s->sin_addr; port = s->sin_port; }
    else if (family == AF_INET6 && salen >= sizeof(struct sockaddr_in6)) { const struct sockaddr_in6 *s = (const void *)sa; addr = &s->sin6_addr; port = s->sin6_port; }
    else return EAI_FAMILY;
    int want_node = node && nodelen, want_service = service && servicelen;
    if (!want_node && !want_service) return EAI_NONAME;
    if (want_node) {
        char name[256] = "";
        if (!(flags & NI_NUMERICHOST)) {
            struct hostent *h;
            Db saved = hosts_db;
            hosts_db = (Db){0};
            while ((h = gethostent()))
                if (h->h_addrtype == family && !memcmp(h->h_addr_list[0], addr, (size_t)h->h_length)) { snprintf(name, sizeof name, "%s", h->h_name); break; }
            db_end(&hosts_db);
            hosts_db = saved;
            if (!*name) {
                const unsigned char *b = addr;
                char q[80];
                if (family == AF_INET) snprintf(q, sizeof q, "%u.%u.%u.%u.in-addr.arpa", b[3], b[2], b[1], b[0]);
                else {
                    int o = 0;
                    for (int i = 15; i >= 0; i--) o += snprintf(q + o, sizeof q - (size_t)o, "%x.%x.", b[i] & 15, b[i] >> 4);
                    snprintf(q + o, sizeof q - (size_t)o, "ip6.arpa");
                }
                if (dns_lookup(q, 12, NULL, name, sizeof name)) name[0] = 0;
            }
        }
        if (!*name) {
            if (flags & NI_NAMEREQD) return EAI_NONAME;
            if (!inet_ntop(family, addr, name, sizeof name)) return EAI_SYSTEM;
            if (family == AF_INET6) {
                uint32_t scope = ((const struct sockaddr_in6 *)(const void *)sa)->sin6_scope_id;
                if (scope) {
                    char ifname[IF_NAMESIZE];
                    size_t l = strlen(name);
                    if (if_indextoname(scope, ifname)) snprintf(name + l, sizeof name - l, "%%%s", ifname);
                    else snprintf(name + l, sizeof name - l, "%%%u", scope);
                }
            }
        }
        if (strlen(name) >= nodelen) return EAI_OVERFLOW;
        strcpy(node, name);
    }
    if (want_service) {
        char name[64];
        struct servent *s = flags & NI_NUMERICSERV ? NULL : getservbyport(port, flags & NI_DGRAM ? "udp" : "tcp");
        if (s) snprintf(name, sizeof name, "%s", s->s_name); else snprintf(name, sizeof name, "%u", ntohs((uint16_t)port));
        if (strlen(name) >= servicelen) return EAI_OVERFLOW;
        strcpy(service, name);
    }
    return 0;
}

/* ---- network interfaces ---- */
static int if_request(unsigned long code, struct ifreq *r) {
    int s = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (s < 0) return -1;
    int rc = ioctl(s, code, r), e = errno;
    close(s);
    errno = e;
    return rc;
}
unsigned if_nametoindex(const char *name) {
    struct ifreq r = {0};
    if (strlen(name) >= IF_NAMESIZE) { errno = ENODEV; return 0; }
    strcpy(r.ifr_name, name);
    return if_request(SIOCGIFINDEX, &r) ? 0 : (unsigned)r.ifr_ifindex;
}
char *if_indextoname(unsigned index, char name[IF_NAMESIZE]) {
    struct ifreq r = {0};
    r.ifr_ifindex = (int)index;
    if (if_request(SIOCGIFNAME, &r)) { if (errno == ENODEV) errno = ENXIO; return NULL; }
    memcpy(name, r.ifr_name, IF_NAMESIZE);
    return name;
}
void if_freenameindex(struct if_nameindex *list) {
    for (struct if_nameindex *p = list; p && p->if_index; p++) free(p->if_name);
    free(list);
}
/* interface names come from /proc/net/dev, so interfaces without an IPv4 address are listed too */
static int by_index(const void *a, const void *b) { unsigned x = ((const struct if_nameindex *)a)->if_index, y = ((const struct if_nameindex *)b)->if_index; return x < y ? -1 : x > y; }
struct if_nameindex *if_nameindex(void) {
    FILE *f = fopen("/proc/net/dev", "re");
    if (!f) return NULL;
    struct if_nameindex *list = NULL;
    size_t n = 0;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        char *colon = strchr(line, ':');
        if (!colon) continue;
        *colon = 0;
        char *name = line + strspn(line, " ");
        unsigned index = if_nametoindex(name);
        if (!index) continue;
        struct if_nameindex *bigger = realloc(list, (n + 2) * sizeof *list);
        if (!bigger) goto fail;
        list = bigger;
        list[n].if_index = index;
        if (!(list[n].if_name = strdup(name))) goto fail;
        list[++n] = (struct if_nameindex){0, NULL};
    }
    fclose(f);
    if (!list) list = calloc(1, sizeof *list);
    else qsort(list, n, sizeof *list, by_index);
    return list;
fail:
    fclose(f);
    if (list) { list[n] = (struct if_nameindex){0, NULL}; if_freenameindex(list); }
    errno = ENOBUFS;
    return NULL;
}
