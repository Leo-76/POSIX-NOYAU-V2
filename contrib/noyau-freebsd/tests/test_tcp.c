#include "t.h"
#include "tcp.h"
int main(void) {
    enum tstate s = tcp_next(CLOSED, E_ACTIVE);
    s = tcp_next(s, E_SYNACK); CHECK(s == ESTABLISHED);
    s = tcp_next(tcp_next(tcp_next(s, E_CLOSE), E_ACK), E_FIN); CHECK(s == TIME_WAIT);
    CHECK(tcp_next(s, E_2MSL) == CLOSED);
    struct cc c; cc_init(&c, 1000);
    cc_ack(&c, 1000, 1000); CHECK(c.cwnd == 11000);
    CHECK(!cc_dupack(&c, 10000, 20000) && !cc_dupack(&c, 10000, 20000) && cc_dupack(&c, 10000, 20000));
    CHECK(c.ssthresh == 5000 && c.cwnd == 8000);
    cc_ack(&c, 1000, 2000); CHECK(c.recovery);
    cc_ack(&c, 18000, 20000); CHECK(!c.recovery && c.cwnd == 5000);
    for (int i = 0; i < 5; i++) cc_ack(&c, 1000, 20000);
    CHECK(c.cwnd == 6000);
    cc_timeout(&c, 6000); CHECK(c.cwnd == 1000 && c.ssthresh == 3000);
    struct rtt r = {0}; rtt_sample(&r, 100); CHECK(r.srtt == 100 && r.rto == 1000);
    return 0;
}
