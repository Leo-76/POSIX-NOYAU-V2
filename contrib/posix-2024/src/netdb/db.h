/* Shared by the readers of /etc/hosts, networks, protocols and services. */
#ifndef PX_NETDB_DB_H
#define PX_NETDB_DB_H

#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdio.h>

/* May be changed before first use. */
extern const char *px_hosts_path, *px_networks_path, *px_protocols_path, *px_services_path;
extern const char *px_resolv_path;
extern int px_dns_port;

enum { PX_DB_TOKENS = 36 };

struct px_db {
    FILE *f;
    int keep_open;
    char line[1024];
    char *token[PX_DB_TOKENS];      /* NULL terminated */
};

void px_db_open(struct px_db *db, const char *path, int keep_open);
/* Number of tokens on the next non-empty line, 0 at the end. */
int px_db_next(struct px_db *db, const char *path);
void px_db_close(struct px_db *db);

struct px_address {
    int family;
    unsigned scope;
    unsigned char bytes[16];
};

/* Fills list from /etc/hosts; returns how many were found. */
int px_hosts_lookup(const char *name, int family, struct px_address *list, int max, char *canon, size_t size);
/* Queries the DNS; returns the count, 0 if none, or an EAI_ code (negative here). */
int px_dns_lookup(const char *name, int family, struct px_address *list, int max, char *canon, size_t size);
int px_dns_reverse(const struct px_address *addr, char *name, size_t size);

#endif
