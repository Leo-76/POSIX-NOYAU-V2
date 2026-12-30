/* Ex. 15.15 to 15.18: Figure 15.33 with XSI memory and three ways to alternate */
#include "apue.h"
/* ex15_15 [sysv|lock|posix] : semaphores, record locks or POSIX semaphores */
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/sem.h>
#include <sys/shm.h>
#define NLOOPS 1000
static int kind, semid, lfd[2];
static sem_t *sems;
static off_t turn[2];

/* byte k of file w is held by side w until its k-th turn is over */
static void lk(int fd, int cmd, int type, off_t off)
{
    struct flock l = { .l_type = (short)type, .l_whence = SEEK_SET, .l_start = off, .l_len = 1 };
    if (fcntl(fd, cmd, &l) < 0) err_sys("lock");
}
static void post(int who)
{
    if (kind == 0) {
        struct sembuf op = { (unsigned short)who, 1, 0 };
        if (semop(semid, &op, 1) < 0) err_sys("semop");
    } else if (kind == 1) {
        lk(lfd[who], F_OFD_SETLK, F_WRLCK, turn[who] + 1);
        lk(lfd[who], F_OFD_SETLK, F_UNLCK, turn[who]);
        turn[who]++;
    } else if (sem_post(&sems[who]) < 0) {
        err_sys("sem_post");
    }
}
static void await(int who, int myfd)
{
    if (kind == 0) {
        struct sembuf op = { (unsigned short)who, -1, 0 };
        if (semop(semid, &op, 1) < 0) err_sys("semop");
    } else if (kind == 1) {
        lk(myfd, F_OFD_SETLKW, F_WRLCK, turn[who]);
        lk(myfd, F_OFD_SETLK, F_UNLCK, turn[who]);
        turn[who]++;
    } else if (sem_wait(&sems[who]) < 0) {
        err_sys("sem_wait");
    }
}
int main(int argc, char *argv[])
{
    kind = argc < 2 ? 0 : strcmp(argv[1], "lock") == 0 ? 1 : strcmp(argv[1], "posix") == 0 ? 2 : 0;
    int shmid = shmget(IPC_PRIVATE, sizeof(long), 0600);
    if (shmid < 0) err_sys("shmget");
    long *area = shmat(shmid, 0, 0);
    shmctl(shmid, IPC_RMID, 0);
    if (area == (void *)-1) err_sys("shmat");
    if (kind == 0) {
        if ((semid = semget(IPC_PRIVATE, 2, 0600)) < 0) err_sys("semget");   /* new: values 0 */
    } else if (kind == 1) {
        for (int i = 0; i < 2; i++) {
            char name[] = "/tmp/ex1515XXXXXX";
            int tmp = mkstemp(name);
            if (tmp < 0 || (lfd[i] = open(name, O_RDWR)) < 0) err_sys("open");
            lk(lfd[i], F_OFD_SETLK, F_WRLCK, 0);
            unlink(name);
            close(tmp);
        }
    } else {
        sems = mmap(0, 2 * sizeof *sems, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        if (sems == MAP_FAILED || sem_init(&sems[0], 1, 0) < 0 || sem_init(&sems[1], 1, 0) < 0)
            err_sys("sem_init");
    }
    /* each waiter needs a description different from the holder's */
    int wfd[2] = { -1, -1 };
    if (kind == 1)
        for (int i = 0; i < 2; i++) {
            char p[64];
            snprintf(p, sizeof p, "/proc/self/fd/%d", lfd[i]);
            if ((wfd[i] = open(p, O_RDWR)) < 0) err_sys("reopen");
        }
    pid_t pid = fork();
    if (pid < 0) err_sys("fork");
    int me = pid == 0;              /* 0 parent, 1 child */
    for (int i = me; i < NLOOPS; i += 2) {
        if (me == 1)
            await(0, wfd[0]);
        long got = (*area)++;
        if (got != i) err_quit("expected %d, got %ld", i, got);
        post(me);
        if (me == 0)
            await(1, wfd[1]);
    }
    if (pid > 0) {
        waitpid(pid, NULL, 0);
        printf("final value %ld\n", *area);
        if (kind == 0) semctl(semid, 0, IPC_RMID);
    }
    return 0;
}
