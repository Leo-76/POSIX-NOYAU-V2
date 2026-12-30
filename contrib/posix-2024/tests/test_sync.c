/* pthread synchronisation, semaphores and <threads.h>, under real contention. */
#include "px_pthread.h"
#include "px_semaphore.h"
#include "px_threads.h"
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#define THREADS 8
#define ROUNDS 20000

static atomic_long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static struct timespec after(clockid_t clock, long ms)
{
    struct timespec t;

    clock_gettime(clock, &t);
    t.tv_nsec += ms * 1000000L;
    t.tv_sec += t.tv_nsec / 1000000000L;
    t.tv_nsec %= 1000000000L;
    return t;
}

static void run(void *(*body)(void *), int n)
{
    pthread_t t[THREADS];

    for (int i = 0; i < n; i++)
        CHECK(pthread_create(&t[i], NULL, body, (void *)(long)i) == 0);
    for (int i = 0; i < n; i++)
        pthread_join(t[i], NULL);
}

static px_pthread_mutex_t lock, recursive, checked;
static px_pthread_spinlock_t spin;
static long counter, spun;

static void *count(void *p)
{
    (void)p;
    for (int i = 0; i < ROUNDS; i++) {
        px_pthread_mutex_lock(&lock);
        counter++;
        px_pthread_mutex_unlock(&lock);
        px_pthread_spin_lock(&spin);
        spun++;
        px_pthread_spin_unlock(&spin);
    }
    return NULL;
}

/* bounded queue: two condition variables */
static px_pthread_cond_t not_empty, not_full;
static int queue[4], head, used;
static long long produced, consumed;

static void *queue_worker(void *p)
{
    int producer = (long)p % 2 == 0;

    for (int i = 1; i <= ROUNDS; i++) {
        px_pthread_mutex_lock(&lock);
        if (producer) {
            while (used == 4)
                px_pthread_cond_wait(&not_full, &lock);
            queue[(head + used++) % 4] = i;
            produced += i;
            px_pthread_cond_signal(&not_empty);
        } else {
            while (used == 0)
                px_pthread_cond_wait(&not_empty, &lock);
            consumed += queue[head];
            head = (head + 1) % 4;
            used--;
            px_pthread_cond_signal(&not_full);
        }
        px_pthread_mutex_unlock(&lock);
    }
    return NULL;
}

static px_pthread_rwlock_t rw;
static long a, b;

static void *readers_writers(void *p)
{
    for (int i = 0; i < ROUNDS / 4; i++) {
        if ((long)p < 2) {
            CHECK(px_pthread_rwlock_wrlock(&rw) == 0);
            a++;
            b++;
        } else {
            CHECK(px_pthread_rwlock_rdlock(&rw) == 0);
            if (a != b)
                failures++;
        }
        px_pthread_rwlock_unlock(&rw);
    }
    return NULL;
}

static px_pthread_barrier_t barrier;
static atomic_int arrived, serials;

static void *meet(void *p)
{
    (void)p;
    for (int round = 1; round <= 500; round++) {
        arrived++;
        if (px_pthread_barrier_wait(&barrier) == PTHREAD_BARRIER_SERIAL_THREAD)
            serials++;
        if (arrived < round * THREADS)
            failures++;
    }
    return NULL;
}

static px_sem_t sem;
static long guarded;

static void *sem_worker(void *p)
{
    (void)p;
    for (int i = 0; i < ROUNDS; i++) {
        px_sem_wait(&sem);
        guarded++;
        px_sem_post(&sem);
    }
    return NULL;
}

static px_pthread_once_t once;
static atomic_int inits, destroyed;
static px_pthread_key_t key;

static void init(void) { usleep(1000); inits++; }
static void destroy(void *v) { destroyed += (int)(long)v; }

static void *specific(void *p)
{
    px_pthread_once(&once, init);
    CHECK(inits == 1 && px_pthread_getspecific(key) == NULL);
    CHECK(px_pthread_setspecific(key, (void *)((long)p + 1)) == 0);
    sched_yield();
    CHECK(px_pthread_getspecific(key) == (void *)((long)p + 1));
    return NULL;
}

static int c11(void *p)
{
    px_thrd_yield();
    return *(int *)p * 2;
}

static void *try_locked(void *p)
{
    struct timespec soon = after(CLOCK_REALTIME, 20);

    CHECK(px_pthread_mutex_trylock(p) == EBUSY);
    CHECK(px_pthread_mutex_timedlock(p, &soon) == ETIMEDOUT);
    CHECK(px_pthread_mutex_unlock(&checked) == EPERM);
    return NULL;
}

int main(void)
{
    pthread_t t;

    run(count, THREADS);
    CHECK(counter == THREADS * ROUNDS && spun == THREADS * ROUNDS);

    px_pthread_mutexattr_t attr;
    px_pthread_mutexattr_init(&attr);
    CHECK(px_pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE) == 0);
    px_pthread_mutex_init(&recursive, &attr);
    CHECK(!px_pthread_mutex_lock(&recursive) && !px_pthread_mutex_lock(&recursive));
    CHECK(!px_pthread_mutex_unlock(&recursive) && !px_pthread_mutex_unlock(&recursive));
    CHECK(px_pthread_mutex_unlock(&recursive) == EPERM);
    px_pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ERRORCHECK);
    px_pthread_mutex_init(&checked, &attr);
    CHECK(!px_pthread_mutex_lock(&checked) && px_pthread_mutex_lock(&checked) == EDEADLK);
    pthread_create(&t, NULL, try_locked, &checked);
    pthread_join(t, NULL);
    CHECK(px_pthread_mutex_destroy(&checked) == EBUSY && !px_pthread_mutex_unlock(&checked));

    run(queue_worker, THREADS);
    CHECK(produced == consumed && used == 0);
    px_pthread_condattr_t ca;
    px_pthread_cond_t mono;
    px_pthread_condattr_init(&ca);
    CHECK(px_pthread_condattr_setclock(&ca, CLOCK_MONOTONIC) == 0);
    px_pthread_cond_init(&mono, &ca);
    struct timespec soon = after(CLOCK_MONOTONIC, 20), now;
    px_pthread_mutex_lock(&lock);
    CHECK(px_pthread_cond_timedwait(&mono, &lock, &soon) == ETIMEDOUT);
    px_pthread_mutex_unlock(&lock);
    clock_gettime(CLOCK_MONOTONIC, &now);
    CHECK(now.tv_sec > soon.tv_sec || (now.tv_sec == soon.tv_sec && now.tv_nsec >= soon.tv_nsec));

    run(readers_writers, THREADS);
    CHECK(a == b && a == 2 * (ROUNDS / 4));
    CHECK(!px_pthread_rwlock_rdlock(&rw) && px_pthread_rwlock_trywrlock(&rw) == EBUSY);
    CHECK(!px_pthread_rwlock_tryrdlock(&rw));
    px_pthread_rwlock_unlock(&rw);
    px_pthread_rwlock_unlock(&rw);
    CHECK(px_pthread_rwlock_unlock(&rw) == EPERM && !px_pthread_rwlock_destroy(&rw));

    CHECK(px_pthread_barrier_init(&barrier, NULL, THREADS) == 0);
    run(meet, THREADS);
    CHECK(serials == 500 && px_pthread_barrier_destroy(&barrier) == 0);

    CHECK(px_sem_init(&sem, 0, 1) == 0);
    run(sem_worker, THREADS);
    int value = 0;
    CHECK(guarded == THREADS * ROUNDS && px_sem_getvalue(&sem, &value) == 0 && value == 1);
    CHECK(px_sem_trywait(&sem) == 0 && px_sem_trywait(&sem) == -1 && errno == EAGAIN);
    soon = after(CLOCK_REALTIME, 20);
    CHECK(px_sem_timedwait(&sem, &soon) == -1 && errno == ETIMEDOUT);

    char name[64];
    snprintf(name, sizeof name, "/px-sem-%ld", (long)getpid());
    px_sem_t *s = px_sem_open(name, O_CREAT | O_EXCL, 0600, 0);
    CHECK(s != NULL && px_sem_open(name, 0) == s);
    CHECK(px_sem_open(name, O_CREAT | O_EXCL, 0600, 0) == NULL && errno == EEXIST);
    pid_t pid = fork();
    if (pid == 0)
        _exit(px_sem_post(s) != 0);
    soon = after(CLOCK_REALTIME, 2000);
    CHECK(px_sem_timedwait(s, &soon) == 0);
    waitpid(pid, NULL, 0);
    CHECK(px_sem_close(s) == 0 && px_sem_close(s) == 0 && px_sem_close(s) == -1);
    CHECK(px_sem_unlink(name) == 0 && px_sem_open(name, 0) == NULL && errno == ENOENT);

    CHECK(px_pthread_key_create(&key, destroy) == 0);
    run(specific, THREADS);
    CHECK(destroyed == THREADS * (THREADS + 1) / 2);
    CHECK(px_pthread_key_delete(key) == 0 && px_pthread_setspecific(key, &once) == EINVAL);

    thrd_t th;
    int in = 21, out = 0;
    CHECK(px_thrd_create(&th, c11, &in) == thrd_success && px_thrd_join(th, &out) == thrd_success && out == 42);
    px_pthread_mutex_t m;
    CHECK(px_mtx_init(&m, mtx_plain) == thrd_success && px_mtx_lock(&m) == thrd_success);
    CHECK(px_mtx_trylock(&m) == thrd_busy && px_mtx_unlock(&m) == thrd_success);

    printf("%ld checks, %ld failures\n", (long)checks, (long)failures);
    return failures != 0;
}
