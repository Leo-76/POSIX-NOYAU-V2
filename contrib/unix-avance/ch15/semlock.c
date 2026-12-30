/* Section 15.8: an XSI semaphore as a lock, released by SEM_UNDO */
#include "apue.h"
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/sem.h>
union semun { int val; struct semid_ds *buf; unsigned short *array; };
static void op(int id, int delta)
{
    struct sembuf s = { 0, (short)delta, SEM_UNDO };
    while (semop(id, &s, 1) < 0)
        if (errno != EINTR)
            err_sys("semop error");
}
int main(void)
{
    int id = semget(IPC_PRIVATE, 1, IPC_CREAT | 0600);
    long *n = mmap(0, sizeof *n, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (id < 0 || n == MAP_FAILED || semctl(id, 0, SETVAL, (union semun){ .val = 1 }) < 0)
        err_sys("setup error");
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    for (int i = 0; i < 20000; i++) {
        op(id, -1);
        (*n)++;
        op(id, 1);
    }
    if (pid > 0) {
        waitpid(pid, NULL, 0);
        printf("counter = %ld\n", *n);
        semctl(id, 0, IPC_RMID);
    }
    return 0;
}
