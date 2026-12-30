/* <netdb.h>; every function is prefixed with px_. */
#ifndef PX_NETDB_H
#define PX_NETDB_H

#include <netdb.h>
#include <netinet/in.h>
#include <stdint.h>
#include <sys/socket.h>

#ifndef NI_NUMERICSCOPE                 /* in POSIX, missing from glibc */
#define NI_NUMERICSCOPE 0x100
#endif

extern const struct in6_addr px_in6addr_any, px_in6addr_loopback;

struct hostent *px_gethostent(void);
struct netent *px_getnetent(void);
struct netent *px_getnetbyname(const char *name);
struct netent *px_getnetbyaddr(uint32_t net, int type);
struct protoent *px_getprotoent(void);
struct protoent *px_getprotobyname(const char *name);
struct protoent *px_getprotobynumber(int number);
struct servent *px_getservent(void);
struct servent *px_getservbyname(const char *name, const char *proto);
struct servent *px_getservbyport(int port, const char *proto);
const char *px_gai_strerror(int error);
void px_freeaddrinfo(struct addrinfo *list);
int px_getaddrinfo(const char *restrict node, const char *restrict service, const struct addrinfo *restrict hints, struct addrinfo **restrict out);
int px_getnameinfo(const struct sockaddr *restrict sa, socklen_t salen, char *restrict host, socklen_t hostlen, char *restrict serv, socklen_t servlen, int flags);

void px_sethostent(int stayopen);
void px_endhostent(void);
void px_setnetent(int stayopen);
void px_endnetent(void);
void px_setprotoent(int stayopen);
void px_endprotoent(void);
void px_setservent(int stayopen);
void px_endservent(void);

#endif
