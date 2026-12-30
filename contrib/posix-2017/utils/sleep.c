#include "common.h"
int main(int argc, char **argv) {
    prog = "sleep";
    if (argc != 2) die(2, "usage: sleep time");
    long n = number(argv[1], "time");
    if (n < 0) die(2, "invalid time");
    struct timespec t = {n, 0};
    while (nanosleep(&t, &t) && errno == EINTR) {}
    return 0;
}
