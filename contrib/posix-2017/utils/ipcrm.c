/* ipcrm: remove System V IPC objects. */
#include "common.h"
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
int main(int argc, char **argv) {
    prog = "ipcrm";
    int c;
    while ((c = getopt(argc, argv, "q:m:s:Q:M:S:")) != -1) {
        if (c == '?') return 1;
        errno = 0;
        char *e;
        long v = strtol(optarg, &e, 0);
        if (*e || !*optarg) die(1, "invalid identifier: %s", optarg);
        int id = (int)v;
        if (isupper(c)) {
            id = c == 'Q' ? msgget((key_t)v, 0) : c == 'M' ? shmget((key_t)v, 0, 0) : semget((key_t)v, 0, 0);
            if (id < 0 || v == IPC_PRIVATE) { warn(optarg); continue; }
        }
        int r = tolower(c) == 'q' ? msgctl(id, IPC_RMID, NULL) : tolower(c) == 'm' ? shmctl(id, IPC_RMID, NULL) : semctl(id, 0, IPC_RMID);
        if (r) warn(optarg);
    }
    return status;
}
