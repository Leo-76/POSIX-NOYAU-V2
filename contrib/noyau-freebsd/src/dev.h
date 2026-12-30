/* Canonical-mode terminal input and C-LOOK disk scheduling (ch. 8). */
#include <stddef.h>
struct tty { char line[128]; size_t n; char ready[256]; size_t rlen; int intr, eof; };
void tty_input(struct tty *t, char c);
size_t tty_read(struct tty *t, char *buf, size_t n);
void clook(unsigned *req, size_t n, unsigned head);
