/* Ex. 15.12: message queue identifiers are not reused at once */
#include "apue.h"
#include <sys/msg.h>
int main(void)
{
    for (int i = 0; i < 5; i++) {
        int id = msgget(IPC_PRIVATE, 0600);
        if (id < 0) err_sys("msgget");
        printf("created and removed %d\n", id);
        msgctl(id, IPC_RMID, NULL);
    }
    for (int i = 0; i < 5; i++) {
        int id = msgget(IPC_PRIVATE, 0600);
        struct { long type; char t[4]; } m = { 1, "x" };
        if (id < 0 || msgsnd(id, &m, sizeof m.t, 0) < 0) err_sys("msgsnd");
        printf("left behind %d\n", id);
        /* without this line the five queues stay until ipcrm or reboot */
        if (getenv("KEEP_QUEUES") == NULL) msgctl(id, IPC_RMID, NULL);
    }
    return 0;
}
