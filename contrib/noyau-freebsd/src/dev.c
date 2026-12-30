#include <stdlib.h>
#include <string.h>
#include "dev.h"
static void flush(struct tty *t) {
    if (t->n <= sizeof t->ready - t->rlen) {
        memcpy(t->ready + t->rlen, t->line, t->n);
        t->rlen += t->n;
    }
    t->n = 0;
}
void tty_input(struct tty *t, char c) {
    switch (c) {
    case 0x7f: case '\b': if (t->n) t->n--; break;          /* erase */
    case 0x15: t->n = 0; break;                             /* ^U kill line */
    case 0x17:                                              /* ^W erase word */
        while (t->n && t->line[t->n - 1] == ' ') t->n--;
        while (t->n && t->line[t->n - 1] != ' ') t->n--;
        break;
    case 0x03: t->intr++; t->n = 0; break;                  /* ^C */
    case 0x04: if (t->n) flush(t); else t->eof = 1; break;  /* ^D */
    case '\r': case '\n':
        t->line[t->n++] = '\n';
        flush(t);
        break;
    default:
        if (t->n < sizeof t->line - 1) t->line[t->n++] = c;
    }
}
size_t tty_read(struct tty *t, char *buf, size_t n) {
    size_t k = 0;
    while (k < n && k < t->rlen) {
        buf[k] = t->ready[k];
        if (buf[k++] == '\n') break;
    }
    memmove(t->ready, t->ready + k, t->rlen - k);
    t->rlen -= k;
    return k;
}
static unsigned start;
static int cmp(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    int wx = x < start, wy = y < start;     /* behind the head: next sweep */
    if (wx != wy) return wx - wy;
    return (x > y) - (x < y);
}
void clook(unsigned *req, size_t n, unsigned head) {
    start = head;
    qsort(req, n, sizeof *req, cmp);
}
