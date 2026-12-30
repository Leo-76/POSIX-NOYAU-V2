/* Ex. 14.6: TELL and WAIT with advisory record locks (Linux OFD locks) */
#include "apue.h"
/*
 * Classic record locks belong to a process and are not inherited by fork, so
 * the handshake cannot be set up before it. Open file description locks are
 * owned by the descriptor: one description per teller, set up before fork.
 * For round k the teller holds byte k; telling takes byte k+1, then drops k.
 */
static int pfd, cfd;                    /* parent's and child's descriptions */
static off_t pk, ck;                    /* next round in each direction */
#define UP (1L << 30)                   /* child-to-parent bytes */

static void ofd(int fd, int cmd, int type, off_t off)
{
    struct flock l = { .l_type = (short)type, .l_whence = SEEK_SET, .l_start = off, .l_len = 1 };
    if (fcntl(fd, cmd, &l) < 0) err_sys("record lock");
}
static void lk_init(void)
{
    char name[] = "/tmp/ex146XXXXXX";
    int tmp = mkstemp(name);
    if (tmp < 0) err_sys("mkstemp");
    pfd = open(name, O_RDWR);
    cfd = open(name, O_RDWR);
    unlink(name);
    close(tmp);
    if (pfd < 0 || cfd < 0) err_sys("open");
    ofd(pfd, F_OFD_SETLK, F_WRLCK, 0);
    ofd(cfd, F_OFD_SETLK, F_WRLCK, UP);
}
static void tell(int fd, off_t base, off_t *k)
{
    ofd(fd, F_OFD_SETLK, F_WRLCK, base + *k + 1);
    ofd(fd, F_OFD_SETLK, F_UNLCK, base + *k);
    ++*k;
}
static void wait_for(int fd, off_t base, off_t *k)
{
    ofd(fd, F_OFD_SETLKW, F_WRLCK, base + *k);
    ofd(fd, F_OFD_SETLK, F_UNLCK, base + *k);
    ++*k;
}
int main(void)
{
    lk_init();
    pid_t pid = fork();
    if (pid < 0) err_sys("fork");
    /* each side drops the other's description: a lock dies with its owner */
    close(pid ? cfd : pfd);
    for (int i = 0; i < 5; i++) {
        if (pid > 0) {
            printf("parent %d\n", i);
            fflush(stdout);
            tell(pfd, 0, &pk);
            wait_for(pfd, UP, &ck);
        } else {
            wait_for(cfd, 0, &pk);
            printf("child %d\n", i);
            fflush(stdout);
            tell(cfd, UP, &ck);
        }
    }
    if (pid > 0) waitpid(pid, NULL, 0);
    return 0;
}
