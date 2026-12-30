#include "tcp.h"
enum tstate tcp_next(enum tstate s, enum tevent e) {
    if (e == E_RST) return s == LISTEN ? LISTEN : CLOSED;
    switch (s) {
    case CLOSED: return e == E_PASSIVE ? LISTEN : e == E_ACTIVE ? SYN_SENT : s;
    case LISTEN: return e == E_SYN ? SYN_RCVD : e == E_CLOSE ? CLOSED : s;
    case SYN_SENT: return e == E_SYNACK ? ESTABLISHED : e == E_SYN ? SYN_RCVD : e == E_CLOSE ? CLOSED : s;
    case SYN_RCVD: return e == E_ACK ? ESTABLISHED : e == E_CLOSE ? FIN_WAIT_1 : s;
    case ESTABLISHED: return e == E_CLOSE ? FIN_WAIT_1 : e == E_FIN ? CLOSE_WAIT : s;
    case FIN_WAIT_1: return e == E_ACK ? FIN_WAIT_2 : e == E_FIN ? CLOSING : e == E_FINACK ? TIME_WAIT : s;
    case FIN_WAIT_2: return e == E_FIN ? TIME_WAIT : s;
    case CLOSE_WAIT: return e == E_CLOSE ? LAST_ACK : s;
    case CLOSING: return e == E_ACK ? TIME_WAIT : s;
    case LAST_ACK: return e == E_ACK ? CLOSED : s;
    case TIME_WAIT: return e == E_2MSL ? CLOSED : s;
    }
    return s;
}
static uint32_t half(uint32_t flight, uint32_t mss) { return flight / 2 > 2 * mss ? flight / 2 : 2 * mss; }
void cc_init(struct cc *c, uint32_t mss) {
    *c = (struct cc){.mss = mss, .cwnd = 10 * mss, .ssthresh = UINT32_MAX};
}
void cc_ack(struct cc *c, uint32_t bytes, uint32_t una) {
    c->dupacks = 0;
    if (c->recovery) {
        if ((int32_t)(una - c->recover) >= 0) { c->recovery = 0; c->cwnd = c->ssthresh; }
        else c->cwnd = (c->cwnd > bytes ? c->cwnd - bytes : 0) + c->mss;   /* partial ack */
        return;
    }
    if (c->cwnd < c->ssthresh) c->cwnd += bytes < c->mss ? bytes : c->mss;
    else if ((c->acked += bytes) >= c->cwnd) { c->acked -= c->cwnd; c->cwnd += c->mss; }
}
int cc_dupack(struct cc *c, uint32_t flight, uint32_t snd_max) {
    if (c->recovery) { c->cwnd += c->mss; return 0; }
    if (++c->dupacks < 3) return 0;
    c->ssthresh = half(flight, c->mss);
    c->cwnd = c->ssthresh + 3 * c->mss;
    c->recover = snd_max;
    c->recovery = 1;
    return 1;
}
void cc_timeout(struct cc *c, uint32_t flight) {
    c->ssthresh = half(flight, c->mss);
    c->cwnd = c->mss;
    c->recovery = c->dupacks = 0;
    c->acked = 0;
}
void rtt_sample(struct rtt *r, int32_t m) {
    if (!r->srtt) { r->srtt = m; r->rttvar = m / 2; }
    else {
        int32_t d = r->srtt > m ? r->srtt - m : m - r->srtt;
        r->rttvar = (3 * r->rttvar + d) / 4;
        r->srtt = (7 * r->srtt + m) / 8;
    }
    r->rto = r->srtt + 4 * r->rttvar;
    if (r->rto < 1000) r->rto = 1000;
    if (r->rto > 60000) r->rto = 60000;
}
