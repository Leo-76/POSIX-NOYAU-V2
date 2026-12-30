/* Ex. 10.12: does a signal cut a huge fwrite short? */
#include "apue.h"
static volatile sig_atomic_t hits;
static void on_alarm(int s) { hits++; ssize_t r = write(2, "signal caught\n", 14); (void)r; }
int main(int argc, char *argv[])
{
    size_t mb = argc > 1 ? (size_t)atol(argv[1]) : 1024;
    char *buf = calloc(mb, 1 << 20);
    FILE *fp = argc > 2 ? fopen(argv[2], "w") : tmpfile();
    if (buf == NULL || fp == NULL)
        err_sys("setup");
    signal_restart(SIGALRM, on_alarm);
    alarm(1);
    time_t start = time(NULL);
    size_t done = fwrite(buf, 1 << 20, mb, fp);
    fprintf(stderr, "fwrite wrote %zu of %zu MiB in about %ld s, %d signal(s)\n",
            done, mb, (long)(time(NULL) - start), (int)hits);
    return 0;
}
