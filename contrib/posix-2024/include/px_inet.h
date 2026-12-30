/* <arpa/inet.h>; every function is prefixed with px_. */
#ifndef PX_INET_H
#define PX_INET_H

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <sys/socket.h>

uint32_t px_htonl(uint32_t v);
uint16_t px_htons(uint16_t v);
const char *px_inet_ntop(int af, const void *restrict src, char *restrict dst, socklen_t size);
int px_inet_pton(int af, const char *restrict src, void *restrict dst);
uint32_t px_ntohl(uint32_t v);
uint16_t px_ntohs(uint16_t v);

in_addr_t px_inet_addr(const char *s);
char *px_inet_ntoa(struct in_addr in);

#endif
