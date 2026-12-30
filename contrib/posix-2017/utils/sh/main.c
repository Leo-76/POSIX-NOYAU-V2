#include "sh.h"
Shell sh;
volatile sig_atomic_t sig_pending[NSIG];

int main(int argc, char **argv) {
    prog = "sh";
    setlocale(LC_CTYPE, "");
    setlocale(LC_COLLATE, "");
    sh.arg0 = argv[0];
    sh.pid = getpid();
    import_environment();
    if (!getvar("IFS") || 1) { setvar("IFS", " \t\n", 0); findvar("IFS")->flags = 0; }
    setvar("OPTIND", "1", 0);
    char num[24];
    snprintf(num, sizeof num, "%ld", (long)getppid());
    setvar("PPID", num, 0);
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof cwd)) setvar("PWD", cwd, V_EXPORT);

    int i = 1, command = 0, from_stdin = 0;
    for (; i < argc && (argv[i][0] == '-' || argv[i][0] == '+') && argv[i][1]; i++) {
        if (!strcmp(argv[i], "--") || !strcmp(argv[i], "-")) { i++; break; }
        int on = argv[i][0] == '-';
        for (const char *c = argv[i] + 1; *c; c++) {
            if (*c == 'c') command = 1; else if (*c == 's') from_stdin = 1; else if (*c == 'i') sh.opt_i = on;
            else {
                char flag[3] = {argv[i][0], *c, 0};
                char *av[] = {"set", flag, *c == 'o' && i + 1 < argc ? argv[++i] : NULL, NULL};
                int special; if (find_builtin("set", &special)(av[2] ? 3 : 2, av)) return 2;
            }
        }
    }
    const char *text = NULL;
    FILE *in = stdin;
    if (command) {
        if (i >= argc) die(2, "-c requires a command");
        text = argv[i++];
        if (i < argc) sh.arg0 = argv[i++];
    } else if (i < argc && !from_stdin) {
        sh.arg0 = argv[i];
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) die(127, "%s: %s", argv[i], strerror(errno));
        int high = fcntl(fd, F_DUPFD_CLOEXEC, 10);
        close(fd);
        in = fdopen(high, "r");
        i++;
    } else if (!sh.opt_i && isatty(0) && isatty(2)) sh.opt_i = 1;
    sh.pos = argv + i; sh.npos = argc - i;

    if (sh.opt_i) {
        signal(SIGINT, SIG_IGN); signal(SIGQUIT, SIG_IGN); signal(SIGTERM, SIG_IGN);
        sh.opt_m = isatty(0);
        if (sh.opt_m) signal(SIGTTOU, SIG_IGN);
        const char *env = getvar("ENV");
        if (env && *env) {
            char *path = expand_heredoc(env);
            FILE *f = fopen(path, "re");
            if (f) { run_parser(parser_file(f, 0), 1); fclose(f); }
            free(path);
        }
        if (!getvar("PS1")) setvar("PS1", getuid() ? "$ " : "# ", 0);
    }
    if (!getvar("PS2")) setvar("PS2", "> ", 0);
    if (!getvar("PS4")) setvar("PS4", "+ ", 0);

    if (command) {
        sigjmp_buf env;
        sh.onerror = &env;
        if (!sigsetjmp(env, 1)) run_string(text);
        do_exit(sh.status);
    }
    /* unbuffered so that commands reading the same input continue where the shell stopped */
    setvbuf(in, NULL, _IONBF, 0);
    sigjmp_buf env;
    sh.onerror = &env;
    if (sigsetjmp(env, 1)) do_exit(sh.status);
    run_parser(parser_file(in, sh.opt_i), sh.opt_i);
    do_exit(sh.status);
}
