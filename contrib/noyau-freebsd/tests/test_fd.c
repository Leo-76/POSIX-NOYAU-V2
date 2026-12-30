#include "t.h"
#include "fd.h"
int main(void) {
    static struct fdtab t; int fd[2]; char b[100] = {0}, big[100] = {0};
    CHECK(fd_pipe(&t, fd) == 0 && fd[0] == 0 && fd[1] == 1);
    CHECK(fd_read(&t, fd[0], b, 1) == -2);
    int d = fd_dup(&t, fd[1]);
    CHECK(d == 2 && fd_write(&t, d, "hello", 5) == 5);
    CHECK(fd_close(&t, fd[1]) == 0);
    CHECK(fd_read(&t, fd[0], b, sizeof b) == 5 && !memcmp(b, "hello", 5));
    CHECK(fd_write(&t, d, big, 100) == PIPE_SZ && fd_write(&t, d, big, 1) == -2);
    CHECK(fd_close(&t, d) == 0);
    CHECK(fd_read(&t, fd[0], b, 100) == PIPE_SZ && fd_read(&t, fd[0], b, 1) == 0);
    CHECK(fd_close(&t, fd[0]) == 0);
    CHECK(fd_pipe(&t, fd) == 0 && fd_close(&t, fd[0]) == 0 && fd_write(&t, fd[1], "x", 1) == -3);
    CHECK(fd_close(&t, fd[1]) == 0);
    return 0;
}
