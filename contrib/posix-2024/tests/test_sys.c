/* <unistd.h>, <fcntl.h>, <sys/stat.h> and <dirent.h>, exercised in a temporary directory. */
#include "px_dirent.h"
#include "px_fcntl.h"
#include "px_stat.h"
#include "px_unistd.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s (errno %d)\n", __FILE__, __LINE__, #cond, errno); \
} while (0)

static void test_files(void)
{
    char buf[64] = {0};
    struct stat a, b;
    int fd = px_open("f", O_RDWR | O_CREAT | O_EXCL, 0640);

    CHECK(fd >= 0);
    CHECK(px_open("f", O_RDWR | O_CREAT | O_EXCL, 0640) == -1 && errno == EEXIST);
    CHECK(px_write(fd, "hello world", 11) == 11);
    CHECK(px_lseek(fd, 0, SEEK_SET) == 0 && px_read(fd, buf, 5) == 5 && memcmp(buf, "hello", 5) == 0);
    CHECK(px_pwrite(fd, "W", 1, 6) == 1 && px_pread(fd, buf, 5, 6) == 5 && memcmp(buf, "World", 5) == 0);
    CHECK(px_fsync(fd) == 0 && px_fdatasync(fd) == 0);
    CHECK(px_ftruncate(fd, 5) == 0 && px_fstat(fd, &a) == 0 && a.st_size == 5);
    CHECK(stat("f", &b) == 0 && a.st_ino == b.st_ino && a.st_mode == b.st_mode);
    CHECK(px_stat("f", &a) == 0 && memcmp(&a.st_mtim, &b.st_mtim, sizeof a.st_mtim) == 0);
    CHECK(px_fchmod(fd, 0600) == 0 && px_stat("f", &a) == 0 && (a.st_mode & 0777) == 0600);
    CHECK(px_chmod("f", 0644) == 0 && px_fchown(fd, -1, -1) == 0 && px_chown("f", -1, -1) == 0);
    CHECK(px_posix_fadvise(fd, 0, 0, POSIX_FADV_NORMAL) == 0);
    CHECK(px_posix_fallocate(fd, 0, 100) == 0 && px_fstat(fd, &a) == 0 && a.st_size == 100);
    CHECK(px_truncate("f", 5) == 0);
    struct timespec times[2] = {{1000, 0}, {2000, 0}};
    CHECK(px_futimens(fd, times) == 0 && px_fstat(fd, &a) == 0 && a.st_mtime == 2000);

    int copy = px_dup(fd);
    CHECK(copy >= 0 && px_dup2(copy, 100) == 100 && px_dup2(100, 100) == 100);
    CHECK(px_dup2(999, 999) == -1 && errno == EBADF);
    CHECK((px_fcntl(100, F_GETFL) & O_ACCMODE) == O_RDWR);
    CHECK(px_lockf(fd, F_TLOCK, 0) == 0 && px_lockf(fd, F_TEST, 0) == 0 && px_lockf(fd, F_ULOCK, 0) == 0);
    CHECK(px_close(copy) == 0 && px_posix_close(100, 0) == 0 && px_close(fd) == 0);
    CHECK(px_close(fd) == -1 && errno == EBADF);

    CHECK(px_access("f", R_OK | W_OK) == 0 && px_access("nothing", F_OK) == -1 && errno == ENOENT);
    CHECK(px_link("f", "hard") == 0 && px_stat("hard", &a) == 0 && a.st_nlink == 2);
    CHECK(px_symlink("f", "soft") == 0 && px_readlink("soft", buf, sizeof buf) == 1 && buf[0] == 'f');
    CHECK(px_lstat("soft", &a) == 0 && S_ISLNK(a.st_mode) && px_lchown("soft", -1, -1) == 0);
    CHECK(px_mkfifo("fifo", 0600) == 0 && px_stat("fifo", &a) == 0 && S_ISFIFO(a.st_mode));
    CHECK(px_mkdir("d", 0700) == 0 && px_chdir("d") == 0);
    CHECK(px_getcwd(buf, 1) == NULL && errno == ERANGE);
    char here[4096], there[4096];
    CHECK(px_getcwd(here, sizeof here) && getcwd(there, sizeof there) && strcmp(here, there) == 0);
    CHECK(px_chdir("..") == 0);
    mode_t old = px_umask(022);
    CHECK(px_umask(old) == 022);
}

static int no_dots(const struct dirent *e) { return e->d_name[0] != '.'; }

static void test_dirent(void)
{
    struct dirent **mine, **theirs;
    int n = px_scandir(".", &mine, no_dots, px_alphasort);
    int m = scandir(".", &theirs, no_dots, alphasort);

    CHECK(n == m && n == 5);
    for (int i = 0; i < n && i < m; i++)
        CHECK(strcmp(mine[i]->d_name, theirs[i]->d_name) == 0);

    px_DIR *d = px_opendir(".");
    CHECK(d != NULL && px_dirfd(d) >= 0);
    px_readdir(d);
    long mark = px_telldir(d);
    char name[256];
    struct dirent *e = px_readdir(d);
    CHECK(e != NULL);
    strcpy(name, e->d_name);
    px_readdir(d);
    px_seekdir(d, mark);
    CHECK((e = px_readdir(d)) != NULL && strcmp(e->d_name, name) == 0);
    px_rewinddir(d);
    int count = 0;
    while (px_readdir(d) != NULL)
        count++;
    CHECK(count == n + 2 && px_closedir(d) == 0);
    CHECK(px_opendir("f") == NULL && errno == ENOTDIR);
}

/* Runs one of the exec functions in a child and returns the exit status. */
static int run_exec(int which)
{
    int status;
    pid_t pid = fork();

    if (pid == 0) {
        char *argv[] = {"sh", "-c", "exit $X", NULL}, *envp[] = {"X=4", NULL};

        setenv("X", "3", 1);
        switch (which) {
        case 0: px_execl("/bin/sh", "sh", "-c", "exit $X", (char *)NULL); break;
        case 1: px_execlp("sh", "sh", "-c", "exit $X", (char *)NULL); break;
        case 2: px_execle("/bin/sh", "sh", "-c", "exit $X", (char *)NULL, envp); break;
        case 3: px_execv("/bin/sh", argv); break;
        case 4: px_execvp("sh", argv); break;
        case 5: px_execve("/bin/sh", argv, envp); break;
        case 6: px_fexecve(open("/bin/sh", O_RDONLY), argv, envp); break;
        }
        px__exit(99);
    }
    waitpid(pid, &status, 0);
    return WEXITSTATUS(status);
}

static void test_process(void)
{
    static const int expected[] = {3, 3, 4, 3, 3, 4, 4};

    for (int i = 0; i < 7; i++)
        CHECK(run_exec(i) == expected[i]);
    CHECK(px_getpid() == getpid() && px_getppid() == getppid() && px_getpgrp() == getpgrp());
    CHECK(px_getsid(0) == getsid(0) && px_getuid() == getuid() && px_geteuid() == geteuid());
    CHECK(px_getgid() == getgid() && px_getegid() == getegid());
    CHECK(px_getgroups(0, NULL) == getgroups(0, NULL));

    int fds[2];
    char c;
    CHECK(px_pipe(fds) == 0 && px_write(fds[1], "z", 1) == 1 && px_read(fds[0], &c, 1) == 1 && c == 'z');
    CHECK(!px_isatty(fds[0]) && px_ttyname(fds[0]) == NULL && errno == ENOTTY);
    px_close(fds[0]);
    px_close(fds[1]);

    char mine[256], theirs[256], swapped[5] = {0};
    CHECK(px_gethostname(mine, sizeof mine) == 0 && gethostname(theirs, sizeof theirs) == 0
          && strcmp(mine, theirs) == 0);
    unsigned char r[300];
    CHECK(px_getentropy(r, 256) == 0 && px_getentropy(r, 257) == -1);
    px_swab("badc", swapped, 4);
    CHECK(strcmp(swapped, "abcd") == 0);
    CHECK(px_alarm(100) == 0 && px_alarm(0) == 100);
    CHECK(px_sleep(0) == 0);
}

static void test_getopt(void)
{
    char *argv[] = {"p", "-ab", "-c", "val", "-dX", "-z", "--", "-a", NULL};
    int c, i = 0;
    const char *expect = "abcd?";

    opterr = 0;
    optind = 1;
    while ((c = px_getopt(8, argv, "abc:d:")) != -1) {
        CHECK(i < 5 && c == expect[i]);
        if (c == 'c')
            CHECK(strcmp(optarg, "val") == 0);
        if (c == 'd')
            CHECK(strcmp(optarg, "X") == 0);
        i++;
    }
    CHECK(i == 5 && optind == 7);
}

int main(void)
{
    char dir[] = "/tmp/pxsysXXXXXX", cleanup[64];

    if (mkdtemp(dir) == NULL || chdir(dir) != 0)
        return 1;
    test_files();
    test_dirent();
    test_process();
    test_getopt();
    if (chdir("/") == 0) {
        snprintf(cleanup, sizeof cleanup, "rm -rf %s", dir);
        if (system(cleanup) != 0)
            puts("could not remove the temporary directory");
    }
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
