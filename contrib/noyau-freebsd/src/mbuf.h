/* Network memory buffers: chains, prepend, trim, copy out (ch. 12). */
#include <stddef.h>
#define MLEN 128
struct mbuf { struct mbuf *next; size_t off, len; unsigned char d[MLEN]; };
struct mbuf *m_from(const void *p, size_t n);                  /* n > 0 */
struct mbuf *m_prepend(struct mbuf *m, const void *p, size_t n);
void m_adj(struct mbuf *m, size_t n);                          /* trim from front */
size_t m_length(const struct mbuf *m);
size_t m_copydata(const struct mbuf *m, size_t off, size_t n, void *out);
void m_freem(struct mbuf *m);
