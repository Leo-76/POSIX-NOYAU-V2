/* A small stub resolver (RFC 1035) over UDP. Truncated replies are not retried over TCP. */
#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "db.h"

enum { TYPE_A = 1, TYPE_CNAME = 5, TYPE_PTR = 12, TYPE_AAAA = 28, PACKET = 1232 };

/* Writes name as labels; returns the length or -1. */
static int encode_name(const char *name, unsigned char *out, size_t size)
{
    size_t at = 0;

    while (*name != '\0') {
        size_t n = strcspn(name, ".");

        if (n == 0 || n > 63 || at + n + 2 > size || at + n + 2 > 255)
            return -1;
        out[at++] = (unsigned char)n;
        memcpy(out + at, name, n);
        at += n;
        name += n;
        if (*name == '.')
            name++;
    }
    out[at++] = 0;
    return (int)at;
}

/* Reads a possibly compressed name at *pos; returns 0, or -1 if malformed. */
static int decode_name(const unsigned char *msg, size_t len, size_t *pos, char *out, size_t size)
{
    size_t at = *pos, used = 0;
    int jumps = 0;

    for (;;) {
        if (at >= len)
            return -1;
        unsigned n = msg[at];

        if (n == 0)
            break;
        if ((n & 0xc0) == 0xc0) {               /* pointer */
            if (at + 1 >= len || ++jumps > 32)
                return -1;
            if (jumps == 1)
                *pos = at + 2;
            at = (n & 0x3f) << 8 | msg[at + 1];
            continue;
        }
        if (n > 63 || at + 1 + n > len || used + n + 2 > size)
            return -1;
        if (used != 0)
            out[used++] = '.';
        for (unsigned i = 0; i < n; i++) {
            unsigned char c = msg[at + 1 + i];

            if (c <= ' ' || c >= 0x7f || c == '.')
                return -1;
            out[used++] = (char)c;
        }
        at += 1 + n;
    }
    out[used] = '\0';
    if (jumps == 0)
        *pos = at + 1;
    return 0;
}

static int name_servers(struct sockaddr_storage *list, socklen_t *len, int max)
{
    struct px_db db = {0};
    int n, count = 0;

    while (count < max && (n = px_db_next(&db, px_resolv_path)) != 0) {
        struct sockaddr_in *v4 = (struct sockaddr_in *)&list[count];
        struct sockaddr_in6 *v6 = (struct sockaddr_in6 *)&list[count];

        if (n < 2 || strcmp(db.token[0], "nameserver") != 0)
            continue;
        memset(&list[count], 0, sizeof list[count]);
        if (inet_pton(AF_INET, db.token[1], &v4->sin_addr) == 1) {
            v4->sin_family = AF_INET;
            v4->sin_port = htons((uint16_t)px_dns_port);
            len[count++] = sizeof *v4;
        } else if (inet_pton(AF_INET6, db.token[1], &v6->sin6_addr) == 1) {
            v6->sin6_family = AF_INET6;
            v6->sin6_port = htons((uint16_t)px_dns_port);
            len[count++] = sizeof *v6;
        }
    }
    px_db_close(&db);
    return count;
}

static long long now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

/* Sends one question and waits for the matching reply. Returns its length or -1. */
static int exchange(const char *name, int type, unsigned char *reply, size_t size)
{
    struct sockaddr_storage server[3];
    socklen_t server_len[3];
    unsigned char query[300] = {0};
    int servers = name_servers(server, server_len, 3), qlen;
    uint16_t id;

    if (getrandom(&id, sizeof id, 0) != sizeof id)
        return -1;
    query[0] = (unsigned char)(id >> 8);
    query[1] = (unsigned char)id;
    query[2] = 1;                               /* recursion desired */
    query[5] = 1;                               /* one question */
    qlen = encode_name(name, query + 12, sizeof query - 16);
    if (qlen < 0)
        return -1;
    qlen += 12;
    query[qlen + 1] = (unsigned char)type;
    query[qlen + 3] = 1;                        /* class IN */
    qlen += 4;
    for (int attempt = 0; attempt < 2; attempt++)
        for (int s = 0; s < servers; s++) {
            int fd = socket(server[s].ss_family, SOCK_DGRAM | SOCK_CLOEXEC, 0);
            long long deadline = now_ms() + 2000;

            if (fd < 0)
                continue;
            /* connecting makes the kernel drop datagrams from anyone else */
            if (connect(fd, (struct sockaddr *)&server[s], server_len[s]) == 0
                && send(fd, query, (size_t)qlen, 0) == qlen) {
                for (;;) {
                    struct pollfd p = {fd, POLLIN, 0};
                    long long left = deadline - now_ms();
                    ssize_t got;

                    if (left <= 0 || poll(&p, 1, (int)left) <= 0)
                        break;
                    got = recv(fd, reply, size, 0);
                    if (got < 0)
                        break;
                    if (got >= qlen && reply[0] == query[0] && reply[1] == query[1] && (reply[2] & 0x80)
                        && reply[5] == 1 && strncasecmp((char *)reply + 12, (char *)query + 12, (size_t)qlen - 16) == 0
                        && memcmp(reply + qlen - 4, query + qlen - 4, 4) == 0) {
                        close(fd);
                        return (int)got;
                    }
                }
            }
            close(fd);
        }
    return -1;
}

/* Walks the answers of one query, following the CNAME chain from `name`. */
static int query(const char *name, int type, struct px_address *list, int max,
                 char *result, size_t size)
{
    unsigned char reply[PACKET];
    char owner[256], wanted[256];
    int len = exchange(name, type, reply, sizeof reply), count = 0, answers, rcode;
    size_t at = 12;

    if (len < 0)
        return EAI_AGAIN;
    rcode = reply[3] & 15;
    if (rcode == 3)
        return EAI_NONAME;
    if (rcode != 0)
        return EAI_AGAIN;
    answers = reply[6] << 8 | reply[7];
    if (decode_name(reply, (size_t)len, &at, wanted, sizeof wanted) != 0)
        return EAI_FAIL;
    at += 4;
    for (int i = 0; i < answers; i++) {
        unsigned rtype, rlen;

        if (decode_name(reply, (size_t)len, &at, owner, sizeof owner) != 0 || at + 10 > (size_t)len)
            break;
        rtype = reply[at] << 8 | reply[at + 1];
        rlen = reply[at + 8] << 8 | reply[at + 9];
        at += 10;
        if (at + rlen > (size_t)len)
            break;
        if (strcasecmp(owner, wanted) == 0) {
            size_t p = at;

            if (rtype == TYPE_CNAME) {
                if (decode_name(reply, (size_t)len, &p, wanted, sizeof wanted) != 0)
                    break;
            } else if (rtype == (unsigned)type && type == TYPE_PTR) {
                if (decode_name(reply, (size_t)len, &p, result, size) == 0)
                    return 1;
            } else if (rtype == (unsigned)type && count < max && rlen == (type == TYPE_A ? 4u : 16u)) {
                memset(&list[count], 0, sizeof list[count]);
                list[count].family = type == TYPE_A ? AF_INET : AF_INET6;
                memcpy(list[count++].bytes, reply + at, rlen);
            }
        }
        at += rlen;
    }
    if (type != TYPE_PTR && count != 0 && result != NULL && strlen(wanted) < size)
        strcpy(result, wanted);
    return count;
}

int px_dns_lookup(const char *name, int family, struct px_address *list, int max, char *canon, size_t size)
{
    int count = 0, error = 0, r;

    if (family == AF_INET || family == AF_UNSPEC) {
        r = query(name, TYPE_A, list, max, canon, size);
        if (r < 0)
            error = r;
        else
            count = r;
    }
    if (family == AF_INET6 || family == AF_UNSPEC) {
        r = query(name, TYPE_AAAA, list + count, max - count, canon, size);
        if (r < 0)
            error = r;
        else
            count += r;
    }
    return count != 0 ? count : error;
}

int px_dns_reverse(const struct px_address *addr, char *name, size_t size)
{
    char question[80], *p = question;
    const unsigned char *b = addr->bytes;

    if (addr->family == AF_INET) {
        snprintf(question, sizeof question, "%u.%u.%u.%u.in-addr.arpa", b[3], b[2], b[1], b[0]);
    } else {
        for (int i = 15; i >= 0; i--)
            p += sprintf(p, "%x.%x.", b[i] & 15, b[i] >> 4);
        strcpy(p, "ip6.arpa");
    }
    return query(question, TYPE_PTR, NULL, 0, name, size);
}
