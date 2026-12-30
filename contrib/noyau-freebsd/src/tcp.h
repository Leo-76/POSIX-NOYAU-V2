/* TCP connection states, NewReno congestion control, RTT estimator (ch. 14). Teaching subset. */
#include <stdint.h>
enum tstate { CLOSED, LISTEN, SYN_SENT, SYN_RCVD, ESTABLISHED, FIN_WAIT_1, FIN_WAIT_2,
              CLOSE_WAIT, CLOSING, LAST_ACK, TIME_WAIT };
enum tevent { E_PASSIVE, E_ACTIVE, E_SYN, E_SYNACK, E_ACK, E_FIN, E_FINACK, E_CLOSE, E_RST, E_2MSL };
enum tstate tcp_next(enum tstate s, enum tevent e);
struct cc { uint32_t mss, cwnd, ssthresh, acked; int dupacks, recovery; uint32_t recover; };
void cc_init(struct cc *c, uint32_t mss);
/* snd_una = new cumulative ack point, snd_max = highest sent */
void cc_ack(struct cc *c, uint32_t bytes, uint32_t snd_una);
int cc_dupack(struct cc *c, uint32_t flight, uint32_t snd_max);   /* 1 = retransmit now */
void cc_timeout(struct cc *c, uint32_t flight);
struct rtt { int32_t srtt, rttvar, rto; };                        /* milliseconds */
void rtt_sample(struct rtt *r, int32_t m);
