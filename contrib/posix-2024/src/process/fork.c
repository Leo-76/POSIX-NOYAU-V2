/* fork - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "atfork.h"

/* Handlers registered with px_pthread_atfork run here. */
pid_t px_fork(void)
{
    pid_t pid;

    for (int i = px_atfork_count - 1; i >= 0; i--)
        if (px_atfork_list[i].prepare != NULL)
            px_atfork_list[i].prepare();
    pid = px__Fork();
    for (int i = 0; i < px_atfork_count; i++) {
        void (*f)(void) = pid == 0 ? px_atfork_list[i].child : px_atfork_list[i].parent;

        if (f != NULL)
            f();
    }
    return pid;
}
