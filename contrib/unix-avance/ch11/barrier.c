/* Fig 11.16: sort in parallel, then merge after a barrier */
#include "apue.h"
#include <pthread.h>
#define NTHR 8
#define NUMNUM 800000L
#define TNUM (NUMNUM / NTHR)
static long nums[NUMNUM], snums[NUMNUM];
static pthread_barrier_t b;
static int cmp(const void *a, const void *c)
{
    long x = *(const long *)a, y = *(const long *)c;
    return (x > y) - (x < y);
}
static void *thr(void *arg)
{
    qsort(&nums[(long)arg], TNUM, sizeof(long), cmp);
    pthread_barrier_wait(&b);
    return NULL;
}
static void merge(void)
{
    long idx[NTHR];
    for (int i = 0; i < NTHR; i++)
        idx[i] = i * TNUM;
    for (long s = 0; s < NUMNUM; s++) {
        long best = LONG_MAX;
        int m = 0;
        for (int i = 0; i < NTHR; i++)
            if (idx[i] < (i + 1) * TNUM && nums[idx[i]] < best) {
                best = nums[idx[i]];
                m = i;
            }
        snums[s] = nums[idx[m]++];
    }
}
int main(void)
{
    srandom(1);
    for (long i = 0; i < NUMNUM; i++)
        nums[i] = random();
    struct timespec a, z;
    clock_gettime(CLOCK_MONOTONIC, &a);
    pthread_barrier_init(&b, NULL, NTHR + 1);
    for (int i = 0; i < NTHR; i++) {
        pthread_t tid;
        int e = pthread_create(&tid, NULL, thr, (void *)(i * TNUM));
        if (e != 0)
            err_exit(e, "can't create thread");
        pthread_detach(tid);
    }
    pthread_barrier_wait(&b);
    merge();
    clock_gettime(CLOCK_MONOTONIC, &z);
    for (long i = 1; i < NUMNUM; i++)
        if (snums[i - 1] > snums[i])
            err_quit("not sorted at %ld", i);
    printf("sorted %ld numbers in %.3f seconds\n", NUMNUM,
           (z.tv_sec - a.tv_sec) + (z.tv_nsec - a.tv_nsec) / 1e9);
    return 0;
}
