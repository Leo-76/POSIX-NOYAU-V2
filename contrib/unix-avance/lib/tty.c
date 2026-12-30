#include "apue.h"

static struct termios saved;
static int saved_fd = -1;
static enum { RESET, RAW, CBREAK } state = RESET;

/* apply a mode, then re-read it: tcsetattr succeeds if any change took */
static int apply(int fd, const struct termios *want, int newstate)
{
    struct termios got;
    if (tcsetattr(fd, TCSAFLUSH, want) < 0)
        return -1;
    if (tcgetattr(fd, &got) < 0 || got.c_iflag != want->c_iflag ||
        got.c_oflag != want->c_oflag || got.c_lflag != want->c_lflag ||
        got.c_cc[VMIN] != want->c_cc[VMIN] || got.c_cc[VTIME] != want->c_cc[VTIME]) {
        tcsetattr(fd, TCSAFLUSH, &saved);
        errno = EINVAL;
        return -1;
    }
    state = newstate;
    saved_fd = fd;
    return 0;
}

static int enter(int fd, int raw)
{
    if (state != RESET) {
        errno = EINVAL;
        return -1;
    }
    if (tcgetattr(fd, &saved) < 0)
        return -1;
    struct termios t = saved;
    t.c_lflag &= ~(ECHO | ICANON);
    if (raw) {
        t.c_lflag &= ~(IEXTEN | ISIG);
        t.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
        t.c_cflag &= ~(CSIZE | PARENB);
        t.c_cflag |= CS8;
        t.c_oflag &= ~OPOST;
    }
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    return apply(fd, &t, raw ? RAW : CBREAK);
}
int tty_cbreak(int fd) { return enter(fd, 0); }
int tty_raw(int fd) { return enter(fd, 1); }

int tty_reset(int fd)
{
    if (state == RESET)
        return 0;
    if (tcsetattr(fd, TCSAFLUSH, &saved) < 0)
        return -1;
    state = RESET;
    return 0;
}

void tty_atexit(void)
{
    if (saved_fd >= 0)
        tty_reset(saved_fd);
}
