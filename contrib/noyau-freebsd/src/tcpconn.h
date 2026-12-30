/* A TCP endpoint exchanging real segments: handshake, sliding window, reassembly,
 * retransmission, fast recovery, orderly close (ch. 14). No options, SACK or urgent data. */
#include <stddef.h>
#include <stdint.h>
#include "tcp.h"
#define TC_MSS 536
#define TC_BUF 8192
#define TC_HDR 20
#define TC_2MSL 4000
typedef void (*tc_emit)(void *ctx, const unsigned char *seg, size_t len);
struct conn {
    enum tstate st;
    uint32_t laddr, raddr; uint16_t lport, rport;
    uint32_t iss, snd_una, snd_nxt, snd_max, snd_wnd, rcv_nxt, bufseq;
    unsigned char sb[TC_BUF]; size_t shead, slen;
    unsigned char rb[TC_BUF], have[TC_BUF]; size_t rhead, rlen;
    int fin_queued, rfin; uint32_t rfin_seq;
    struct cc cc; struct rtt rtt;
    uint64_t now, timer, rtt_start; uint32_t rtt_seq; int timing;
    tc_emit emit; void *ctx;
};
void tc_init(struct conn *c, uint32_t laddr, uint16_t lport, uint32_t raddr, uint16_t rport,
             uint32_t iss, tc_emit emit, void *ctx);
void tc_listen(struct conn *c);
void tc_connect(struct conn *c, uint64_t now);
size_t tc_send(struct conn *c, const void *p, size_t n, uint64_t now);   /* bytes accepted */
size_t tc_recv(struct conn *c, void *p, size_t n);
void tc_close(struct conn *c, uint64_t now);
void tc_input(struct conn *c, const unsigned char *seg, size_t len, uint64_t now);
void tc_tick(struct conn *c, uint64_t now);
