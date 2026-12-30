/* <termios.h>; every function is prefixed with px_. */
#ifndef PX_TERMIOS_H
#define PX_TERMIOS_H

#include <termios.h>
#include <sys/ioctl.h>
#include <sys/types.h>

speed_t px_cfgetispeed(const struct termios *t);
speed_t px_cfgetospeed(const struct termios *t);
int px_cfsetispeed(struct termios *t, speed_t speed);
int px_cfsetospeed(struct termios *t, speed_t speed);
int px_tcdrain(int fd);
int px_tcflow(int fd, int action);
int px_tcflush(int fd, int queue);
int px_tcgetattr(int fd, struct termios *t);
pid_t px_tcgetsid(int fd);
int px_tcgetwinsize(int fd, struct winsize *size);
int px_tcsendbreak(int fd, int duration);
int px_tcsetattr(int fd, int actions, const struct termios *t);
int px_tcsetwinsize(int fd, const struct winsize *size);

#endif
