/* The <netdb.h> database functions. They use static storage, as specified. */
#include <arpa/inet.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include "px_netdb.h"
#include "db.h"

static struct px_db hosts, networks, protocols, services;

/* ---- hosts ---- */

void px_sethostent(int stayopen) { px_db_open(&hosts, px_hosts_path, stayopen); }
void px_endhostent(void) { px_db_close(&hosts); }

struct hostent *px_gethostent(void)
{
    static struct hostent h;
    static unsigned char address[16];
    static char *list[2];
    int n;

    while ((n = px_db_next(&hosts, px_hosts_path)) != 0) {
        int family = strchr(hosts.token[0], ':') != NULL ? AF_INET6 : AF_INET;

        if (n < 2 || inet_pton(family, hosts.token[0], address) != 1)
            continue;
        list[0] = (char *)address;
        list[1] = NULL;
        h.h_name = hosts.token[1];
        h.h_aliases = hosts.token + 2;
        h.h_addrtype = family;
        h.h_length = family == AF_INET ? 4 : 16;
        h.h_addr_list = list;
        return &h;
    }
    return NULL;
}

/* ---- networks ---- */

void px_setnetent(int stayopen) { px_db_open(&networks, px_networks_path, stayopen); }
void px_endnetent(void) { px_db_close(&networks); }

struct netent *px_getnetent(void)
{
    static struct netent e;
    int n;

    while ((n = px_db_next(&networks, px_networks_path)) != 0) {
        if (n < 2)
            continue;
        e.n_name = networks.token[0];
        e.n_net = inet_network(networks.token[1]);
        e.n_addrtype = AF_INET;
        e.n_aliases = networks.token + 2;
        return &e;
    }
    return NULL;
}

static int has_name(const char *wanted, const char *name, char **aliases)
{
    if (strcasecmp(wanted, name) == 0)
        return 1;
    while (*aliases != NULL)
        if (strcasecmp(wanted, *aliases++) == 0)
            return 1;
    return 0;
}

struct netent *px_getnetbyname(const char *name)
{
    struct netent *e;

    px_setnetent(0);
    while ((e = px_getnetent()) != NULL && !has_name(name, e->n_name, e->n_aliases))
        ;
    return e;
}

struct netent *px_getnetbyaddr(uint32_t net, int type)
{
    struct netent *e;

    px_setnetent(0);
    while ((e = px_getnetent()) != NULL && !(e->n_addrtype == type && e->n_net == net))
        ;
    return e;
}

/* ---- protocols ---- */

void px_setprotoent(int stayopen) { px_db_open(&protocols, px_protocols_path, stayopen); }
void px_endprotoent(void) { px_db_close(&protocols); }

struct protoent *px_getprotoent(void)
{
    static struct protoent e;
    int n;

    while ((n = px_db_next(&protocols, px_protocols_path)) != 0) {
        if (n < 2)
            continue;
        e.p_name = protocols.token[0];
        e.p_proto = atoi(protocols.token[1]);
        e.p_aliases = protocols.token + 2;
        return &e;
    }
    return NULL;
}

struct protoent *px_getprotobyname(const char *name)
{
    struct protoent *e;

    px_setprotoent(0);
    while ((e = px_getprotoent()) != NULL && !has_name(name, e->p_name, e->p_aliases))
        ;
    return e;
}

struct protoent *px_getprotobynumber(int number)
{
    struct protoent *e;

    px_setprotoent(0);
    while ((e = px_getprotoent()) != NULL && e->p_proto != number)
        ;
    return e;
}

/* ---- services ---- */

void px_setservent(int stayopen) { px_db_open(&services, px_services_path, stayopen); }
void px_endservent(void) { px_db_close(&services); }

struct servent *px_getservent(void)
{
    static struct servent e;
    int n;

    while ((n = px_db_next(&services, px_services_path)) != 0) {
        char *slash;
        long port;

        if (n < 2 || (slash = strchr(services.token[1], '/')) == NULL)
            continue;
        port = strtol(services.token[1], NULL, 10);
        if (port < 0 || port > 65535)
            continue;
        e.s_name = services.token[0];
        e.s_port = htons((uint16_t)port);       /* network byte order */
        e.s_proto = slash + 1;
        e.s_aliases = services.token + 2;
        return &e;
    }
    return NULL;
}

struct servent *px_getservbyname(const char *name, const char *proto)
{
    struct servent *e;

    px_setservent(0);
    while ((e = px_getservent()) != NULL
           && !((proto == NULL || strcmp(proto, e->s_proto) == 0) && has_name(name, e->s_name, e->s_aliases)))
        ;
    return e;
}

struct servent *px_getservbyport(int port, const char *proto)
{
    struct servent *e;

    px_setservent(0);
    while ((e = px_getservent()) != NULL
           && !(e->s_port == port && (proto == NULL || strcmp(proto, e->s_proto) == 0)))
        ;
    return e;
}
