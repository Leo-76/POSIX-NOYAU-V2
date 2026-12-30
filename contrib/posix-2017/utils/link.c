#include "common.h"
int main(int argc, char **argv) {
    prog = "link";
    if (argc != 3) die(2, "usage: link file1 file2");
    if (link(argv[1], argv[2])) warn(argv[2]);
    return status;
}
