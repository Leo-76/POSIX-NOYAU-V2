/* Fig 15.31: where the various kinds of data live */
#include "apue.h"
#include <sys/ipc.h>
#include <sys/shm.h>
#define ARRAY_SIZE 40000
#define MALLOC_SIZE 100000
#define SHM_SIZE 100000
char array[ARRAY_SIZE];
int main(void)
{
    char *ptr, *shm;
    printf("array[] from %p to %p\n", (void *)&array[0], (void *)&array[ARRAY_SIZE]);
    printf("stack around %p\n", (void *)&ptr);
    if ((ptr = malloc(MALLOC_SIZE)) == NULL)
        err_sys("malloc error");
    printf("malloced from %p to %p\n", (void *)ptr, (void *)(ptr + MALLOC_SIZE));
    int id = shmget(IPC_PRIVATE, SHM_SIZE, 0600);
    if (id < 0)
        err_sys("shmget error");
    shm = shmat(id, 0, 0);
    /* mark for removal at once so the segment cannot leak */
    shmctl(id, IPC_RMID, 0);
    if (shm == (void *)-1)
        err_sys("shmat error");
    printf("shared memory attached from %p to %p\n", (void *)shm, (void *)(shm + SHM_SIZE));
    shmdt(shm);
    free(ptr);
    return 0;
}
