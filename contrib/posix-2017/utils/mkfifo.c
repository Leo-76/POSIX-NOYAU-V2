#include "mode.h"
int main(int argc, char **argv) {
    prog = "mkfifo";
    const char *mode = NULL; int c;
    while ((c = getopt(argc, argv, "m:")) != -1) { if (c == 'm') mode = optarg; else return 2; }
    NEXT(argv, argc);
    if (!argc) die(2, "missing operand");
    mode_t m = mode ? parse_mode(mode, 0666) : 0;
    for (int i = 0; i < argc; i++)
        if (mkfifo(argv[i], 0666) || (mode && chmod(argv[i], m))) warn(argv[i]);
    return status;
}
