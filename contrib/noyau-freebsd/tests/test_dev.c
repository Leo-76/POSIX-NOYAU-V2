#include "t.h"
#include "dev.h"
int main(void) {
    static struct tty t; char b[64];
    for (const char *s = "ls -x\x7fl junk\x17/\nab"; *s; s++) tty_input(&t, *s);
    CHECK(tty_read(&t, b, sizeof b) == 8 && !memcmp(b, "ls -l /\n", 8));
    CHECK(tty_read(&t, b, sizeof b) == 0);
    tty_input(&t, 0x15); tty_input(&t, 0x04);
    CHECK(t.eof);
    tty_input(&t, 3);
    CHECK(t.intr == 1);
    unsigned r[] = {10, 90, 40, 60};
    clook(r, 4, 50);
    CHECK(r[0] == 60 && r[1] == 90 && r[2] == 10 && r[3] == 40);
    return 0;
}
