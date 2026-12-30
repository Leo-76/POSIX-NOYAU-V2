#include <string.h>
#include "ip.h"
#include "tcpconn.h"
enum { FIN = 1, SYN = 2, RST = 4, PSH = 8, ACK = 16 };
static void put16(unsigned char *p, uint32_t v) { p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v; }
static void put32(unsigned char *p, uint32_t v) { put16(p, v >> 16); put16(p + 2, v); }
static uint32_t get16(const unsigned char *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t get32(const unsigned char *p) { return get16(p) << 16 | get16(p + 2); }
static int lt(uint32_t a, uint32_t b) { return (int32_t)(a - b) < 0; }

/* Checksum over the IPv4 pseudo-header and the segment. */
static uint16_t cksum(uint32_t src, uint32_t dst, const unsigned char *seg, size_t len) {
    unsigned char b[12 + TC_HDR + TC_MSS];
    put32(b, src); put32(b + 4, dst); b[8] = 0; b[9] = 6; put16(b + 10, (uint32_t)len);
    memcpy(b + 12, seg, len);
    return in_cksum(b, 12 + len);
}
static void xmit(struct conn *c, uint32_t seq, int flags, size_t off, size_t n) {
    unsigned char s[TC_HDR + TC_MSS] = {0};
    put16(s, c->lport); put16(s + 2, c->rport); put32(s + 4, seq);
    put32(s + 8, flags & ACK ? c->rcv_nxt : 0);
    s[12] = 5 << 4; s[13] = (unsigned char)flags;
    put16(s + 14, (uint32_t)(TC_BUF - c->rlen));
    for (size_t i = 0; i < n; i++) s[TC_HDR + i] = c->sb[(c->shead + off + i) % TC_BUF];
    put16(s + 16, cksum(c->laddr, c->raddr, s, TC_HDR + n));
    c->emit(c->ctx, s, TC_HDR + n);
}
static void arm(struct conn *c) { c->timer = c->now + (uint64_t)c->rtt.rto; }
static void sent(struct conn *c, uint32_t end) {
    if (lt(c->snd_max, end)) {
        if (!c->timing) { c->timing = 1; c->rtt_seq = end; c->rtt_start = c->now; }
        c->snd_max = end;
    }
    if (!c->timer) arm(c);
}
static int can_send(enum tstate s) {
    return s == ESTABLISHED || s == CLOSE_WAIT || s == FIN_WAIT_1 || s == CLOSING || s == LAST_ACK;
}
static void output(struct conn *c) {
    if (c->st == SYN_SENT || c->st == SYN_RCVD) {
        if (c->snd_nxt == c->iss) {
            xmit(c, c->iss, c->st == SYN_SENT ? SYN : SYN | ACK, 0, 0);
            c->snd_nxt = c->iss + 1;
            sent(c, c->snd_nxt);
        }
        return;
    }
    if (!can_send(c->st)) return;
    uint32_t win = c->cc.cwnd < c->snd_wnd ? c->cc.cwnd : c->snd_wnd;
    for (;;) {
        uint32_t off = c->snd_nxt - c->bufseq, flight = c->snd_nxt - c->snd_una;
        if (off >= c->slen || flight >= win) break;
        size_t n = c->slen - off;
        if (n > TC_MSS) n = TC_MSS;
        if (n > win - flight) n = win - flight;
        xmit(c, c->snd_nxt, ACK | PSH, off, n);
        c->snd_nxt += (uint32_t)n;
        sent(c, c->snd_nxt);
    }
    if (c->fin_queued && c->snd_nxt == c->bufseq + c->slen) {
        xmit(c, c->snd_nxt, FIN | ACK, 0, 0);
        sent(c, ++c->snd_nxt);
    }
    if (c->slen && !c->snd_wnd && !c->timer) arm(c);       /* persist timer */
}
static void event(struct conn *c, enum tevent e) {
    c->st = tcp_next(c->st, e);
    if (c->st == TIME_WAIT) c->timer = c->now + TC_2MSL;
    if (c->st == CLOSED) c->timer = 0;
}
void tc_init(struct conn *c, uint32_t la, uint16_t lp, uint32_t ra, uint16_t rp, uint32_t iss, tc_emit emit, void *ctx) {
    memset(c, 0, sizeof *c);
    c->laddr = la; c->lport = lp; c->raddr = ra; c->rport = rp;
    c->iss = c->snd_una = c->snd_nxt = c->snd_max = iss;
    c->bufseq = iss + 1;
    c->emit = emit; c->ctx = ctx;
    c->rtt.rto = 1000;
    cc_init(&c->cc, TC_MSS);
}
void tc_listen(struct conn *c) { event(c, E_PASSIVE); }
void tc_connect(struct conn *c, uint64_t now) { c->now = now; event(c, E_ACTIVE); output(c); }
size_t tc_send(struct conn *c, const void *p, size_t n, uint64_t now) {
    c->now = now;
    if (c->fin_queued || (c->st != SYN_SENT && c->st != SYN_RCVD && c->st != ESTABLISHED && c->st != CLOSE_WAIT)) return 0;
    if (n > TC_BUF - c->slen) n = TC_BUF - c->slen;
    for (size_t i = 0; i < n; i++) c->sb[(c->shead + c->slen + i) % TC_BUF] = ((const unsigned char *)p)[i];
    c->slen += n;
    output(c);
    return n;
}
size_t tc_recv(struct conn *c, void *p, size_t n) {
    if (n > c->rlen) n = c->rlen;
    for (size_t i = 0; i < n; i++) ((unsigned char *)p)[i] = c->rb[(c->rhead + i) % TC_BUF];
    c->rhead = (c->rhead + n) % TC_BUF;
    c->rlen -= n;
    return n;
}
void tc_close(struct conn *c, uint64_t now) {
    c->now = now;
    if (c->fin_queued) return;
    if (c->st == LISTEN || c->st == SYN_SENT) { event(c, E_CLOSE); return; }
    if (c->st != ESTABLISHED && c->st != CLOSE_WAIT && c->st != SYN_RCVD) return;
    c->fin_queued = 1;
    event(c, E_CLOSE);
    output(c);
}
static void process_ack(struct conn *c, uint32_t ack, uint32_t wnd, int pure) {
    if (lt(c->snd_una, ack) && !lt(c->snd_max, ack)) {
        uint32_t acked = ack - c->snd_una;
        if (lt(c->bufseq, ack)) {
            size_t n = ack - c->bufseq;
            if (n > c->slen) n = c->slen;             /* the rest is our FIN */
            c->shead = (c->shead + n) % TC_BUF;
            c->slen -= n;
            c->bufseq += (uint32_t)n;
        }
        c->snd_una = ack;
        if (lt(c->snd_nxt, ack)) c->snd_nxt = ack;
        c->snd_wnd = wnd;
        if (c->timing && !lt(ack, c->rtt_seq)) { rtt_sample(&c->rtt, (int32_t)(c->now - c->rtt_start)); c->timing = 0; }
        cc_ack(&c->cc, acked, ack);
        c->timer = 0;
        if (c->snd_una != c->snd_max) arm(c);
        if (c->st == SYN_RCVD) event(c, E_ACK);
        else if (c->fin_queued && ack == c->bufseq + c->slen + 1) event(c, E_ACK);
        if (c->cc.recovery && c->snd_una != c->snd_max && can_send(c->st)) {   /* partial ack: resend the hole */
            size_t n = c->slen < TC_MSS ? c->slen : TC_MSS;
            xmit(c, c->snd_una, n ? ACK : FIN | ACK, c->snd_una - c->bufseq, n);
        }
    } else if (ack == c->snd_una) {
        if (pure && wnd == c->snd_wnd && c->snd_una != c->snd_max && can_send(c->st)) {
            if (cc_dupack(&c->cc, c->snd_max - c->snd_una, c->snd_max)) {
                size_t n = c->slen < TC_MSS ? c->slen : TC_MSS;
                c->timing = 0;
                xmit(c, c->snd_una, n ? ACK : FIN | ACK, 0, n);
            }
        }
        c->snd_wnd = wnd;
    }
}
void tc_input(struct conn *c, const unsigned char *s, size_t len, uint64_t now) {
    c->now = now;
    if (len < TC_HDR || len > TC_HDR + TC_MSS) return;
    if (cksum(c->raddr, c->laddr, s, len) != 0 || get16(s) != c->rport || get16(s + 2) != c->lport) return;
    uint32_t seq = get32(s + 4), ack = get32(s + 8), wnd = get16(s + 14);
    int fl = s[13];
    size_t n = len - TC_HDR;
    const unsigned char *d = s + TC_HDR;

    if (c->st == CLOSED) {                                  /* no connection: reset the peer */
        if ((fl & (ACK | RST)) == ACK) xmit(c, ack, RST, 0, 0);
        return;
    }
    if (c->st == LISTEN) {
        if ((fl & (SYN | ACK | RST)) != SYN) return;
        c->rcv_nxt = seq + 1;
        c->snd_wnd = wnd;
        event(c, E_SYN);
        output(c);
        return;
    }
    if (c->st == SYN_SENT) {
        if ((fl & ACK) && ack != c->iss + 1) return;
        if (fl & RST) { if (fl & ACK) event(c, E_RST); return; }
        if ((fl & (SYN | ACK)) != (SYN | ACK)) return;      /* simultaneous open unsupported */
        c->rcv_nxt = seq + 1;
        event(c, E_SYNACK);
        process_ack(c, ack, wnd, 0);
        xmit(c, c->snd_nxt, ACK, 0, 0);
        output(c);
        return;
    }
    if (fl & RST) { if (seq == c->rcv_nxt) event(c, E_RST); return; }
    if (fl & SYN) {                                         /* retransmitted handshake */
        if (c->st == SYN_RCVD) { c->snd_nxt = c->iss; output(c); }
        else xmit(c, c->snd_nxt, ACK, 0, 0);
        return;
    }
    if (!(fl & ACK)) return;
    process_ack(c, ack, wnd, !n && !(fl & FIN));
    if (c->st == CLOSED || c->st == SYN_RCVD) return;

    int need_ack = n || (fl & FIN);
    if (c->st == TIME_WAIT && (fl & FIN)) c->timer = now + TC_2MSL;
    if ((fl & FIN) && !c->rfin && !lt(seq + (uint32_t)n, c->rcv_nxt)) { c->rfin = 1; c->rfin_seq = seq + (uint32_t)n; }
    int32_t off = (int32_t)(seq - c->rcv_nxt);
    for (size_t i = 0; i < n; i++) {
        int64_t at = (int64_t)off + (int64_t)i;
        if (at < 0 || at >= (int64_t)(TC_BUF - c->rlen)) continue;
        size_t k = (c->rhead + c->rlen + (size_t)at) % TC_BUF;
        c->rb[k] = d[i];
        c->have[k] = 1;
    }
    while (c->rlen < TC_BUF) {
        size_t k = (c->rhead + c->rlen) % TC_BUF;
        if (!c->have[k]) break;
        c->have[k] = 0;
        c->rlen++;
        c->rcv_nxt++;
    }
    if (c->rfin && c->rcv_nxt == c->rfin_seq) { c->rcv_nxt++; event(c, E_FIN); }
    if (need_ack) xmit(c, c->snd_nxt, ACK, 0, 0);
    output(c);
}
void tc_tick(struct conn *c, uint64_t now) {
    c->now = now;
    if (!c->timer || now < c->timer) return;
    c->timer = 0;
    if (c->st == TIME_WAIT) { event(c, E_2MSL); return; }
    if (c->snd_una == c->snd_max) {                         /* window probe */
        if (c->slen && !c->snd_wnd && can_send(c->st)) {
            xmit(c, c->snd_nxt, ACK, 0, 1);
            c->snd_max = c->snd_nxt + 1;
            arm(c);
        }
        return;
    }
    cc_timeout(&c->cc, c->snd_max - c->snd_una);
    c->rtt.rto = c->rtt.rto > 30000 ? 60000 : c->rtt.rto * 2;
    c->timing = 0;                                          /* Karn */
    c->snd_nxt = c->snd_una;
    if (!c->snd_wnd && can_send(c->st) && c->slen) { xmit(c, c->snd_una, ACK, 0, 1); arm(c); return; }
    output(c);
    if (!c->timer && c->snd_una != c->snd_max) arm(c);
}
