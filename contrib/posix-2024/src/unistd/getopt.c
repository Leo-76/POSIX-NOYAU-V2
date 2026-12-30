/* getopt - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Uses the libc's optarg, optind, opterr and optopt. Set optind to 1 to restart. */
int px_getopt(int argc, char *const argv[], const char *options)
{
    static int pos = 1;
    static int last_index = 1;
    const char *spec;
    char *arg;
    int c, quiet = options[0] == ':';

    if (optind == 0) {
        optind = 1;
        pos = 1;
    }
    if (optind != last_index)
        pos = 1;
    optarg = NULL;
    if (optind >= argc || (arg = argv[optind]) == NULL || arg[0] != '-' || arg[1] == '\0')
        return -1;
    if (strcmp(arg, "--") == 0) {
        last_index = ++optind;
        return -1;
    }
    c = (unsigned char)arg[pos++];
    spec = c == ':' ? NULL : strchr(options, c);
    if (spec == NULL) {
        optopt = c;
        if (opterr && !quiet)
            fprintf(stderr, "%s: invalid option -- '%c'\n", argv[0], c);
        c = '?';
    } else if (spec[1] == ':') {
        if (arg[pos] != '\0') {
            optarg = arg + pos;
        } else if (optind + 1 < argc) {
            optarg = argv[++optind];
        } else {
            optopt = c;
            if (opterr && !quiet)
                fprintf(stderr, "%s: option requires an argument -- '%c'\n", argv[0], c);
            c = quiet ? ':' : '?';
        }
        optind++;
        pos = 1;
        last_index = optind;
        return c;
    }
    if (arg[pos] == '\0') {
        optind++;
        pos = 1;
    }
    last_index = optind;
    return c;
}
