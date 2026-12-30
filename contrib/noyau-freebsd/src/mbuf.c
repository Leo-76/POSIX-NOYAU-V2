#include <stdlib.h>
#include <string.h>
#include "mbuf.h"
struct mbuf *m_from(const void *p, size_t n) {
    struct mbuf *head = NULL, **tail = &head;
    const unsigned char *s = p;
    while (n) {
        struct mbuf *m = calloc(1, sizeof *m);
        if (!m) { m_freem(head); return NULL; }
        m->len = n < MLEN ? n : MLEN;
        memcpy(m->d, s, m->len);
        s += m->len; n -= m->len;
        *tail = m; tail = &m->next;
    }
    return head;
}
struct mbuf *m_prepend(struct mbuf *m, const void *p, size_t n) {
    if (n <= m->off) {
        m->off -= n; m->len += n;
        memcpy(m->d + m->off, p, n);
        return m;
    }
    if (n > MLEN) return NULL;
    struct mbuf *h = calloc(1, sizeof *h);
    if (!h) return NULL;
    h->off = MLEN - n;               /* leave headroom for later headers */
    h->len = n;
    memcpy(h->d + h->off, p, n);
    h->next = m;
    return h;
}
void m_adj(struct mbuf *m, size_t n) {
    for (; m && n; m = m->next) {
        size_t k = n < m->len ? n : m->len;
        m->off += k; m->len -= k; n -= k;
    }
}
size_t m_length(const struct mbuf *m) {
    size_t n = 0;
    for (; m; m = m->next) n += m->len;
    return n;
}
size_t m_copydata(const struct mbuf *m, size_t off, size_t n, void *out) {
    size_t done = 0;
    for (; m && done < n; m = m->next) {
        if (off >= m->len) { off -= m->len; continue; }
        size_t k = m->len - off;
        if (k > n - done) k = n - done;
        memcpy((unsigned char *)out + done, m->d + m->off + off, k);
        done += k; off = 0;
    }
    return done;
}
void m_freem(struct mbuf *m) {
    while (m) { struct mbuf *n = m->next; free(m); m = n; }
}
