/* tput: clear, initialise or reset the terminal, using the ANSI/VT100 control sequences. */
#include "common.h"
int main(int argc, char **argv) {
    prog = "tput";
    const char *type = getenv("TERM");
    int i = 1;
    if (i < argc && !strncmp(argv[i], "-T", 2)) type = argv[i][2] ? argv[i++] + 2 : (i += 2, argv[i - 1]);
    if (!type || !*type || !strcmp(type, "dumb")) die(2, "no terminal type");
    if (i >= argc) die(2, "usage: tput [-T type] clear|init|reset");
    for (; i < argc; i++) {
        if (!strcmp(argv[i], "clear")) fputs("\033[H\033[2J\033[3J", stdout);
        else if (!strcmp(argv[i], "init")) fputs("\033[!p\033[?3;4l\033[4l\033>", stdout);
        else if (!strcmp(argv[i], "reset")) fputs("\033c\033]104\007\033[!p\033[?3;4l\033[4l\033>", stdout);
        else die(4, "unknown operand: %s", argv[i]);
    }
    return finish();
}
