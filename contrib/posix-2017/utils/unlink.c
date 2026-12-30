#include "common.h"
int main(int argc, char **argv) {
    prog = "unlink";
    if (argc != 2) die(2, "usage: unlink file");
    if (unlink(argv[1])) warn(argv[1]);
    return status;
}
