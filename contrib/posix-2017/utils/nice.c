#include "common.h"
int main(int argc, char **argv) {
    prog = "nice";
    long inc = 10; int c;
    while ((c = getopt(argc, argv, "+n:")) != -1) { if (c == 'n') inc = number(optarg, "increment"); else return 125; }
    NEXT(argv, argc);
    if (!argc) { errno = 0; int v = nice(0); if (v == -1 && errno) die(125, "%s", strerror(errno)); printf("%d\n", v); return finish(); }
    errno = 0;
    if (nice((int)inc) == -1 && errno) warn("cannot set priority");
    execvp(argv[0], argv);
    die(errno == ENOENT ? 127 : 126, "%s: %s", argv[0], strerror(errno));
}
