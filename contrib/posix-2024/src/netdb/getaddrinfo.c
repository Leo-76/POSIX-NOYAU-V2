/* getaddrinfo, getnameinfo and their helpers. */
#include <arpa/inet.h>
#include <errno.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>
#include "px_netdb.h"
#include "db.h"

enum { MAX_ADDRESSES = 32 };

const struct in6_addr px_in6addr_any = {{{0}}};
const struct in6_addr px_in6addr_loopback = {{{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}}};

const char *px_gai_strerror(int error)
{
    switch (error) {
    case 0:            return "Success";
    case EAI_AGAIN:    return "Temporary failure in name resolution";
    case EAI_BADFLAGS: return "Bad value for ai_flags";
    case EAI_FAIL:     return "Non-recoverable failure in name resolution";
    case EAI_FAMILY:   return "ai_family not supported";
    case EAI_MEMORY:   return "Memory allocation failure";
    case EAI_NONAME:   return "Name or service not known";
    case EAI_SERVICE:  return "Servname not supported for ai_socktype";
    case EAI_SOCKTYPE: return "ai_socktype not supported";
    case EAI_SYSTEM:   return "System error";
    case EAI_OVERFLOW: return "Argument buffer overflow";
    default:           return "Unknown error";
    }
}

int px_hosts_lookup(const char *name, int family, struct px_address *list, int max, char *canon, size_t size)
{
    struct px_db db = {0};
    int n, count = 0;

    while (count < max && (n = px_db_next(&db, px_hosts_path)) != 0) {
        struct px_address a = {0};
        int i = 1;

        a.family = strchr(db.token[0], ':') != NULL ? AF_INET6 : AF_INET;
        if (n < 2 || (family != AF_UNSPEC && family != a.family) || inet_pton(a.family, db.token[0], a.bytes) != 1)
            continue;
        while (i < n && strcasecmp(db.token[i], name) != 0)
            i++;
        if (i == n)
            continue;
        if (count == 0 && canon != NULL && strlen(db.token[1]) < size)
            strcpy(canon, db.token[1]);
        list[count++] = a;
    }
    px_db_close(&db);
    return count;
}

/* "1.2.3.4" or "fe80::1%eth0" */
static int numeric(const char *node, struct px_address *a)
{
    char copy[INET6_ADDRSTRLEN + IF_NAMESIZE + 1], *zone;

    memset(a, 0, sizeof *a);
    if (inet_aton(node, (struct in_addr *)a->bytes) != 0) {
        a->family = AF_INET;
        return 1;
    }
    if (strlen(node) >= sizeof copy)
        return 0;
    strcpy(copy, node);
    zone = strchr(copy, '%');
    if (zone != NULL)
        *zone++ = '\0';
    if (inet_pton(AF_INET6, copy, a->bytes) != 1)
        return 0;
    a->family = AF_INET6;
    if (zone != NULL) {
        a->scope = if_nametoindex(zone);
        if (a->scope == 0)
            a->scope = (unsigned)strtoul(zone, NULL, 10);
        if (a->scope == 0)
            return 0;
    }
    return 1;
}

/* Port in network order for one protocol, or -1 if the service has none. */
static int service_port(const char *service, const char *proto, int flags)
{
    char *end;
    unsigned long n;

    if (service == NULL)
        return 0;
    n = strtoul(service, &end, 10);
    if (*service >= '0' && *service <= '9' && *end == '\0')
        return n <= 65535 ? htons((uint16_t)n) : -1;
    if (flags & AI_NUMERICSERV)
        return -1;
    struct servent *s = px_getservbyname(service, proto);
    return s != NULL ? s->s_port : -1;
}

void px_freeaddrinfo(struct addrinfo *list)
{
    while (list != NULL) {
        struct addrinfo *next = list->ai_next;

        free(list->ai_canonname);
        free(list);                 /* the address is in the same block */
        list = next;
    }
}

static struct addrinfo *entry(const struct px_address *a, int socktype, int protocol, int port)
{
    struct block {
        struct addrinfo ai;
        struct sockaddr_storage addr;
    } *b = calloc(1, sizeof *b);

    if (b == NULL)
        return NULL;
    b->ai.ai_family = a->family;
    b->ai.ai_socktype = socktype;
    b->ai.ai_protocol = protocol;
    b->ai.ai_addr = (struct sockaddr *)&b->addr;
    if (a->family == AF_INET) {
        struct sockaddr_in *s = (struct sockaddr_in *)&b->addr;

        s->sin_family = AF_INET;
        s->sin_port = (in_port_t)port;
        memcpy(&s->sin_addr, a->bytes, 4);
        b->ai.ai_addrlen = sizeof *s;
    } else {
        struct sockaddr_in6 *s = (struct sockaddr_in6 *)&b->addr;

        s->sin6_family = AF_INET6;
        s->sin6_port = (in_port_t)port;
        s->sin6_scope_id = a->scope;
        memcpy(&s->sin6_addr, a->bytes, 16);
        b->ai.ai_addrlen = sizeof *s;
    }
    return &b->ai;
}

static void map_v4(struct px_address *a)
{
    unsigned char v4[4];

    memcpy(v4, a->bytes, 4);
    memset(a->bytes, 0, 10);
    memset(a->bytes + 10, 0xff, 2);
    memcpy(a->bytes + 12, v4, 4);
    a->family = AF_INET6;
}

/* Resolves node to at most MAX_ADDRESSES addresses; returns the count or EAI_*. */
static int resolve(const char *node, int family, int flags, struct px_address *list, char *canon, size_t size)
{
    int n;

    if (node == NULL) {
        int passive = flags & AI_PASSIVE, count = 0;

        if (family != AF_INET6) {
            memset(&list[count], 0, sizeof *list);
            list[count].family = AF_INET;
            if (!passive)
                memcpy(list[count].bytes, "\x7f\0\0\1", 4);
            count++;
        }
        if (family != AF_INET) {
            memset(&list[count], 0, sizeof *list);
            list[count].family = AF_INET6;
            if (!passive)
                list[count].bytes[15] = 1;
            count++;
        }
        return count;
    }
    snprintf(canon, size, "%s", node);
    if (numeric(node, &list[0])) {
        if (family == AF_INET6 && list[0].family == AF_INET && (flags & AI_V4MAPPED))
            map_v4(&list[0]);
        return family == AF_UNSPEC || family == list[0].family ? 1 : EAI_NONAME;
    }
    if (flags & AI_NUMERICHOST)
        return EAI_NONAME;
    n = px_hosts_lookup(node, family, list, MAX_ADDRESSES, canon, size);
    if (n == 0)
        n = px_dns_lookup(node, family, list, MAX_ADDRESSES, canon, size);
    if (family == AF_INET6 && (flags & AI_V4MAPPED) && (n <= 0 || (flags & AI_ALL))) {
        int have = n > 0 ? n : 0;
        int extra = px_hosts_lookup(node, AF_INET, list + have, MAX_ADDRESSES - have, NULL, 0);

        if (extra == 0)
            extra = px_dns_lookup(node, AF_INET, list + have, MAX_ADDRESSES - have, canon, size);
        for (int i = 0; i < extra; i++)
            map_v4(&list[have + i]);
        if (extra > 0)
            n = have + extra;
    }
    return n != 0 ? n : EAI_NONAME;
}

int px_getaddrinfo(const char *restrict node, const char *restrict service,
                   const struct addrinfo *restrict hints, struct addrinfo **restrict out)
{
    static const struct {
        int socktype, protocol;
        const char *proto;
    } kinds[] = {{SOCK_STREAM, IPPROTO_TCP, "tcp"}, {SOCK_DGRAM, IPPROTO_UDP, "udp"}, {SOCK_RAW, 0, NULL}};
    int flags = hints != NULL ? hints->ai_flags : 0, family = hints != NULL ? hints->ai_family : AF_UNSPEC;
    int socktype = hints != NULL ? hints->ai_socktype : 0, protocol = hints != NULL ? hints->ai_protocol : 0;
    int ports[3], use[3], any = 0, count;
    struct px_address list[MAX_ADDRESSES];
    struct addrinfo *head = NULL, **tail = &head;
    char canon[256];

    if (flags & ~(AI_PASSIVE | AI_CANONNAME | AI_NUMERICHOST | AI_NUMERICSERV | AI_V4MAPPED | AI_ALL | AI_ADDRCONFIG))
        return EAI_BADFLAGS;
    if ((flags & AI_CANONNAME) && node == NULL)
        return EAI_BADFLAGS;
    if (family != AF_UNSPEC && family != AF_INET && family != AF_INET6)
        return EAI_FAMILY;
    if (node == NULL && service == NULL)
        return EAI_NONAME;
    if (socktype != 0 && socktype != SOCK_STREAM && socktype != SOCK_DGRAM && socktype != SOCK_RAW)
        return EAI_SOCKTYPE;
    for (int i = 0; i < 3; i++) {
        use[i] = (socktype == 0 || socktype == kinds[i].socktype)
              && (protocol == 0 || kinds[i].protocol == 0 || protocol == kinds[i].protocol);
        if (service != NULL && kinds[i].proto == NULL)
            use[i] = 0;                     /* raw sockets have no ports */
        if (!use[i])
            continue;
        ports[i] = service_port(service, kinds[i].proto, flags);
        if (ports[i] < 0)
            use[i] = 0;
        else
            any = 1;
    }
    if (!any)
        return EAI_SERVICE;
    count = resolve(node, family, flags, list, canon, sizeof canon);
    if (count < 0)
        return count;
    for (int a = 0; a < count; a++)
        for (int i = 0; i < 3; i++) {
            if (!use[i])
                continue;
            *tail = entry(&list[a], kinds[i].socktype, protocol != 0 ? protocol : kinds[i].protocol, ports[i]);
            if (*tail == NULL) {
                px_freeaddrinfo(head);
                return EAI_MEMORY;
            }
            tail = &(*tail)->ai_next;
        }
    if (head != NULL && (flags & AI_CANONNAME)) {
        head->ai_canonname = strdup(canon);
        if (head->ai_canonname == NULL) {
            px_freeaddrinfo(head);
            return EAI_MEMORY;
        }
    }
    *out = head;
    return 0;
}

/* The name for an address from /etc/hosts, then the DNS. */
static int reverse(const struct px_address *a, char *name, size_t size)
{
    struct px_db db = {0};
    int n, found = 0;

    while (!found && (n = px_db_next(&db, px_hosts_path)) != 0) {
        unsigned char bytes[16];
        int family = strchr(db.token[0], ':') != NULL ? AF_INET6 : AF_INET;

        if (n >= 2 && family == a->family && inet_pton(family, db.token[0], bytes) == 1
            && memcmp(bytes, a->bytes, family == AF_INET ? 4 : 16) == 0 && strlen(db.token[1]) < size) {
            strcpy(name, db.token[1]);
            found = 1;
        }
    }
    px_db_close(&db);
    return found || px_dns_reverse(a, name, size) == 1;
}

int px_getnameinfo(const struct sockaddr *restrict sa, socklen_t salen, char *restrict host, socklen_t hostlen,
                   char *restrict serv, socklen_t servlen, int flags)
{
    struct px_address a = {0};
    int port;

    if (flags & ~(NI_NOFQDN | NI_NUMERICHOST | NI_NAMEREQD | NI_NUMERICSERV | NI_NUMERICSCOPE | NI_DGRAM))
        return EAI_BADFLAGS;
    if (sa->sa_family == AF_INET && salen >= sizeof(struct sockaddr_in)) {
        const struct sockaddr_in *s = (const struct sockaddr_in *)sa;

        memcpy(a.bytes, &s->sin_addr, 4);
        port = s->sin_port;
    } else if (sa->sa_family == AF_INET6 && salen >= sizeof(struct sockaddr_in6)) {
        const struct sockaddr_in6 *s = (const struct sockaddr_in6 *)sa;

        memcpy(a.bytes, &s->sin6_addr, 16);
        a.scope = s->sin6_scope_id;
        port = s->sin6_port;
    } else {
        return EAI_FAMILY;
    }
    a.family = sa->sa_family;
    if (host != NULL && hostlen != 0) {
        char name[256];

        if (!(flags & NI_NUMERICHOST) && reverse(&a, name, sizeof name)) {
            if (flags & NI_NOFQDN) {
                char local[256];

                if (gethostname(local, sizeof local) == 0) {
                    char *mine = strchr(local, '.'), *dot = strchr(name, '.');

                    if (mine != NULL && dot != NULL && strcasecmp(mine, dot) == 0)
                        *dot = '\0';
                }
            }
        } else {
            if (flags & NI_NAMEREQD)
                return EAI_NONAME;
            if (inet_ntop(a.family, a.bytes, name, sizeof name) == NULL)
                return EAI_SYSTEM;
            if (a.scope != 0) {
                char zone[IF_NAMESIZE + 16], ifname[IF_NAMESIZE];

                if (!(flags & NI_NUMERICSCOPE) && if_indextoname(a.scope, ifname) != NULL)
                    snprintf(zone, sizeof zone, "%%%s", ifname);
                else
                    snprintf(zone, sizeof zone, "%%%u", a.scope);
                strncat(name, zone, sizeof name - strlen(name) - 1);
            }
        }
        if (strlen(name) >= hostlen)
            return EAI_OVERFLOW;
        strcpy(host, name);
    }
    if (serv != NULL && servlen != 0) {
        struct servent *s = (flags & NI_NUMERICSERV) ? NULL : px_getservbyport(port, flags & NI_DGRAM ? "udp" : "tcp");
        int need = s != NULL ? snprintf(serv, servlen, "%s", s->s_name)
                             : snprintf(serv, servlen, "%u", ntohs((uint16_t)port));

        if (need < 0 || (socklen_t)need >= servlen)
            return EAI_OVERFLOW;
    }
    return 0;
}
