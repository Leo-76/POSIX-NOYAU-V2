/* Section 15.7: XSI message queues, messages taken by type */
#include "apue.h"
#include <sys/ipc.h>
#include <sys/msg.h>
struct mymsg { long type; char text[64]; };
int main(void)
{
    int id = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    if (id < 0)
        err_sys("msgget error");
    struct mymsg m;
    for (long t = 3; t >= 1; t--) {
        m.type = t;
        snprintf(m.text, sizeof m.text, "message of type %ld", t);
        if (msgsnd(id, &m, sizeof m.text, 0) < 0)
            err_ret("msgsnd error");
    }
    for (int i = 0; i < 3; i++) {       /* -3: lowest type first */
        if (msgrcv(id, &m, sizeof m.text, -3, IPC_NOWAIT) < 0)
            err_ret("msgrcv error");
        else
            printf("%ld: %s\n", m.type, m.text);
    }
    msgctl(id, IPC_RMID, NULL);
    return 0;
}
