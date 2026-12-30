#include "t.h"
#include "mbuf.h"
int main(void) {
    static unsigned char in[300], out[320];
    for (int i = 0; i < 300; i++) in[i] = (unsigned char)i;
    struct mbuf *m = m_from(in, 300);
    CHECK(m && m_length(m) == 300);
    m = m_prepend(m, "TCP!", 4);
    m = m_prepend(m, "IP", 2);
    CHECK(m && m_length(m) == 306);
    CHECK(m_copydata(m, 0, 8, out) == 8 && !memcmp(out, "IPTCP!\0\1", 8));
    m_adj(m, 6);
    CHECK(m_copydata(m, 0, sizeof out, out) == 300 && !memcmp(out, in, 300));
    m_freem(m);
    return 0;
}
