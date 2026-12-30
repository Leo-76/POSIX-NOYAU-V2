#include "t.h"
#include "tcpconn.h"
#define QN 512
struct pkt { unsigned char d[TC_HDR + TC_MSS]; size_t len; uint64_t at; int to, used; };
static struct pkt q[QN];
static uint64_t now; static uint32_t rnd; static int loss;
static uint32_t roll(void) { rnd = rnd * 1103515245u + 12345u; return rnd >> 16; }
/* Lossy link: drops, duplicates, reorders, corrupts. */
static void emit(void *ctx, const unsigned char *s, size_t len) {
    int to = *(int *)ctx, copies = 1;
    if ((int)(roll() % 100) < loss) return;
    if (loss && roll() % 100 < 5) copies = 2;
    while (copies--) {
        int i = 0;
        while (i < QN && q[i].used) i++;
        if (i == QN) return;
        memcpy(q[i].d, s, len);
        if (loss && roll() % 100 < 3) q[i].d[roll() % len] ^= 0x10;
        q[i].len = len; q[i].to = to; q[i].used = 1;
        q[i].at = now + 5 + (loss ? roll() % 40 : 0);
    }
}
static void run(uint32_t seed, int pct, int slow_reader) {
    static struct conn c[2]; static int peer[2] = {1, 0};
    static unsigned char src[2][100000], dst[2][100000];
    size_t total[2] = {100000, 30000}, sent_[2] = {0, 0}, got[2] = {0, 0};
    memset(q, 0, sizeof q); now = 0; rnd = seed; loss = pct;
    for (int s = 0; s < 2; s++)
        for (size_t i = 0; i < total[s]; i++) src[s][i] = (unsigned char)roll();
    /* initial sequence numbers near the wrap point */
    tc_init(&c[0], 1, 1000, 2, 80, 0xfffff000u, emit, &peer[0]);
    tc_init(&c[1], 2, 80, 1, 1000, 0xffffff00u, emit, &peer[1]);
    tc_listen(&c[1]);
    tc_connect(&c[0], now);
    for (; now < 3000000; now++) {
        for (int i = 0; i < QN; i++)
            if (q[i].used && q[i].at <= now) {
                struct pkt p = q[i];
                q[i].used = 0;
                tc_input(&c[p.to], p.d, p.len, now);
            }
        for (int s = 0; s < 2; s++) {
            tc_tick(&c[s], now);
            if (sent_[s] < total[s]) sent_[s] += tc_send(&c[s], src[s] + sent_[s], total[s] - sent_[s], now);
            else tc_close(&c[s], now);
            if (!slow_reader || now % 3000 == 0) {
                int r = 1 - s;
                got[r] += tc_recv(&c[s], dst[r] + got[r], sizeof dst[r] - got[r]);
            }
        }
        if (c[0].st == CLOSED && c[1].st == CLOSED) break;
    }
    for (int s = 0; s < 2; s++) got[1 - s] += tc_recv(&c[s], dst[1 - s] + got[1 - s], sizeof dst[0] - got[1 - s]);
    if (got[0] != total[0] || got[1] != total[1] || c[0].st != CLOSED || c[1].st != CLOSED)
        fprintf(stderr, "seed %u loss %d slow %d: got %zu %zu states %d %d t=%llu\n", seed, pct, slow_reader,
                got[0], got[1], c[0].st, c[1].st, (unsigned long long)now);
    CHECK(got[0] == total[0] && got[1] == total[1]);
    CHECK(!memcmp(src[0], dst[0], total[0]) && !memcmp(src[1], dst[1], total[1]));
    CHECK(c[0].st == CLOSED && c[1].st == CLOSED);
}
int main(void) {
    run(1, 0, 0);
    run(1, 0, 1);
    for (uint32_t seed = 1; seed <= 20; seed++) run(seed, 10, 0);
    for (uint32_t seed = 1; seed <= 5; seed++) run(seed, 10, 1);
    return 0;
}
