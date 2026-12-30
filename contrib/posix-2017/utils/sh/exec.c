/* Execution of the command tree. */
#include "sh.h"

void shell_error(const char *fmt, ...) {
    va_list ap;
    fputs("sh: ", stderr);
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fputc('\n', stderr);
    sh.status = 2;
    if (sh.onerror) siglongjmp(*sh.onerror, 1);
    exit(2);
}
void do_exit(int code) {
    static int leaving;
    sh.status = code;
    if (sh.trap[0] && *sh.trap[0] && !leaving) {
        leaving = 1;
        char *t = xstrdup(sh.trap[0]);
        sh.brk = sh.cont = sh.ret = 0;
        run_string(t);
    }
    fflush(NULL);
    if (sh.subshell) _exit(code);
    exit(code);
}
void run_traps(void) {
    for (int s = 1; s < NSIG; s++) {
        if (!sig_pending[s]) continue;
        sig_pending[s] = 0;
        if (sh.trap[s] && *sh.trap[s]) {
            int st = sh.status;
            char *t = xstrdup(sh.trap[s]);
            run_string(t);
            free(t);
            sh.status = st;
        }
    }
}

/* ---- redirection ---- */
static struct { int fd, saved; } *saves; static int nsaves, csaves;
static void remember(int fd) {
    if (nsaves == csaves) saves = xrealloc(saves, (size_t)(csaves = csaves * 2 + 8) * sizeof *saves);
    int copy = fcntl(fd, F_DUPFD_CLOEXEC, 10);
    saves[nsaves].fd = fd; saves[nsaves++].saved = copy;
}
void restore_redirs(int mark) {
    fflush(NULL);
    while (nsaves > mark) {
        nsaves--;
        if (saves[nsaves].saved >= 0) { dup2(saves[nsaves].saved, saves[nsaves].fd); close(saves[nsaves].saved); }
        else close(saves[nsaves].fd);
    }
}
static int here_document(const char *text) {
    char name[] = "/tmp/shXXXXXX";
    int fd = mkstemp(name);
    if (fd < 0) return -1;
    unlink(name);
    size_t n = strlen(text);
    if (write(fd, text, n) != (ssize_t)n || lseek(fd, 0, SEEK_SET)) { close(fd); return -1; }
    return fd;
}
int apply_redirs(Redir *r, int save) {
    fflush(NULL);
    for (; r; r = r->next) {
        char *w = NULL;
        int fd = -1;
        if (r->op == R_HERE) {
            char *body = r->quoted ? xstrdup(r->here ? r->here : "") : expand_heredoc(r->here ? r->here : "");
            fd = here_document(body);
            free(body);
            if (fd < 0) { warn("here-document"); return -1; }
        } else {
            w = expand_string(r->word, 0);
            if (r->op == R_DUPIN || r->op == R_DUPOUT) {
                if (save) remember(r->fd);
                if (!strcmp(w, "-")) { close(r->fd); free(w); continue; }
                char *e; long from = strtol(w, &e, 10);
                if (*e || !*w || fcntl((int)from, F_GETFD) < 0) { fprintf(stderr, "sh: %s: bad file descriptor\n", w); free(w); return -1; }
                if (from != r->fd) dup2((int)from, r->fd);
                free(w);
                continue;
            }
            int fl = r->op == R_IN ? O_RDONLY : r->op == R_APPEND ? O_WRONLY | O_CREAT | O_APPEND :
                     r->op == R_RDWR ? O_RDWR | O_CREAT : O_WRONLY | O_CREAT | O_TRUNC;
            if (r->op == R_OUT && sh.opt_C) {
                struct stat st;
                if (!stat(w, &st) && S_ISREG(st.st_mode)) { fprintf(stderr, "sh: %s: file exists\n", w); free(w); return -1; }
                if (stat(w, &st)) fl |= O_EXCL;
            }
            fd = open(w, fl, 0666);
            if (fd < 0) { fprintf(stderr, "sh: %s: %s\n", w, strerror(errno)); free(w); return -1; }
            free(w);
        }
        if (fd != r->fd) {
            if (save) remember(r->fd);
            dup2(fd, r->fd);
            close(fd);
        } else if (save) { if (nsaves == csaves) saves = xrealloc(saves, (size_t)(csaves = csaves * 2 + 8) * sizeof *saves); saves[nsaves].fd = fd; saves[nsaves++].saved = -1; }
    }
    return 0;
}

/* ---- processes ---- */
static void child_setup(void) {
    sh.subshell = 1;
    sh.onerror = NULL;
    for (int s = 1; s < NSIG; s++) if (sh.trap[s] && *sh.trap[s]) { signal(s, SIG_DFL); free(sh.trap[s]); sh.trap[s] = NULL; }
    free(sh.trap[0]); sh.trap[0] = NULL;
}
static pid_t dofork(void) {
    fflush(NULL);
    pid_t p = fork();
    if (p < 0) shell_error("cannot fork: %s", strerror(errno));
    return p;
}
static int wait_for(pid_t p) {
    int st;
    while (waitpid(p, &st, sh.opt_m ? WUNTRACED : 0) < 0) {
        if (errno != EINTR) return 127;
        run_traps();
    }
    if (WIFSTOPPED(st)) { add_job(p, "stopped job"); return 128 + WSTOPSIG(st); }
    if (WIFSIGNALED(st)) { if (WTERMSIG(st) != SIGINT && WTERMSIG(st) != SIGPIPE) fprintf(stderr, "%s\n", strsignal(WTERMSIG(st))); return 128 + WTERMSIG(st); }
    return WEXITSTATUS(st);
}
/* run a node in a forked child: never returns */
static void in_child(Node *n) {
    child_setup();
    sigjmp_buf env;
    sh.onerror = &env;
    if (sigsetjmp(env, 1)) do_exit(sh.status);
    sh.loops = 0;
    run_node(n);
    do_exit(sh.status);
}
char *command_substitution(const char *text) {
    int fd[2];
    if (pipe(fd)) shell_error("pipe: %s", strerror(errno));
    pid_t p = dofork();
    if (!p) {
        close(fd[0]);
        if (fd[1] != 1) { dup2(fd[1], 1); close(fd[1]); }
        child_setup();
        sigjmp_buf env;
        sh.onerror = &env;
        if (sigsetjmp(env, 1)) do_exit(sh.status);
        run_string(text);
        do_exit(sh.status);
    }
    close(fd[1]);
    char *o = NULL; size_t n = 0, cap = 0;
    for (;;) {
        if (n + 4097 > cap) o = xrealloc(o, cap = cap * 2 + 8192);
        ssize_t r = read(fd[0], o + n, 4096);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        n += (size_t)r;
    }
    close(fd[0]);
    sh.substatus = wait_for(p); sh.subst_ran = 1;
    size_t k = 0;
    for (size_t i = 0; i < n; i++) if (o[i]) o[k++] = o[i];
    while (k && o[k - 1] == '\n') k--;
    o[k] = 0;
    return o;
}
char *find_in_path(const char *name) {
    if (strchr(name, '/')) return xstrdup(name);
    const char *path = getvar("PATH");
    if (!path) path = "/usr/bin:/bin";
    for (;;) {
        size_t n = strcspn(path, ":");
        char *full = xrealloc(NULL, n + strlen(name) + 3);
        sprintf(full, "%.*s/%s", (int)(n ? n : 1), n ? path : ".", name);
        struct stat st;
        if (!stat(full, &st) && S_ISREG(st.st_mode) && !access(full, X_OK)) return full;
        free(full);
        if (!path[n]) return NULL;
        path += n + 1;
    }
}
static void exec_external(char **argv) {
    char **env = environment();
    char *path = find_in_path(argv[0]);
    if (!path) { fprintf(stderr, "sh: %s: not found\n", argv[0]); _exit(127); }
    execve(path, argv, env);
    if (errno == ENOEXEC) {                        /* a script without #!: interpret it here */
        int argc = 0; while (argv[argc]) argc++;
        child_setup();
        sh.arg0 = path; sh.pos = argv + 1; sh.npos = argc - 1;
        FILE *f = fopen(path, "r");
        if (f) { run_parser(parser_file(f, 0), 0); do_exit(sh.status); }
    }
    fprintf(stderr, "sh: %s: %s\n", argv[0], strerror(errno));
    _exit(errno == ENOENT ? 127 : 126);
}

static void errexit(void) {
    if (sh.status && sh.opt_e && !sh.noerrexit) do_exit(sh.status);
}
static void call_function(Node *body, int argc, char **argv) {
    char **pos = sh.pos; int npos = sh.npos, loops = sh.loops;
    sh.pos = argv + 1; sh.npos = argc - 1; sh.loops = 0;
    sh.funcs++;
    run_node(body);
    sh.funcs--;
    sh.ret = 0;
    sh.pos = pos; sh.npos = npos; sh.loops = loops;
}
static void trace(char **assign, int na, Strs *w) {
    const char *ps4 = getvar("PS4");
    fputs(ps4 ? ps4 : "+ ", stderr);
    for (int i = 0; i < na; i++) fprintf(stderr, "%s ", assign[i]);
    for (int i = 0; i < w->n; i++) fprintf(stderr, "%s%s", i ? " " : "", w->v[i]);
    fputc('\n', stderr);
}
static void simple(Node *n) {
    Strs w = {0};
    sh.subst_ran = 0;
    /* export and readonly keep assignment semantics for their arguments */
    int decl = n->nwords && (!strcmp(n->words[0], "export") || !strcmp(n->words[0], "readonly"));
    for (int i = 0; i < n->nwords; i++) {
        const char *eq = strchr(n->words[i], '=');
        if (decl && i && eq && eq != n->words[i] && strspn(n->words[i], "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == (size_t)(eq - n->words[i]))
            strs_add(&w, expand_string(n->words[i], 1));
        else expand_fields(n->words[i], &w);
    }
    char **assigns = n->nassigns ? xrealloc(NULL, (size_t)n->nassigns * sizeof *assigns) : NULL;
    for (int i = 0; i < n->nassigns; i++) {
        char *eq = strchr(n->assigns[i], '=');
        char *v = expand_string(eq + 1, 1);
        size_t l = (size_t)(eq - n->assigns[i]) + 1;
        assigns[i] = xrealloc(NULL, l + strlen(v) + 1);
        memcpy(assigns[i], n->assigns[i], l); strcpy(assigns[i] + l, v);
        free(v);
    }
    if (sh.opt_x && (w.n || n->nassigns)) trace(assigns, n->nassigns, &w);
    int special = 0;
    Builtin b = w.n ? find_builtin(w.v[0], &special) : NULL;
    Node *fn = w.n && !special ? find_function(w.v[0]) : NULL;
    int keep = !w.n || (b && special && !fn);     /* assignments persist */
    struct Old { char *name, *value; int flags, existed; } *old = NULL;
    if (!keep && n->nassigns) old = xrealloc(NULL, (size_t)n->nassigns * sizeof *old);
    for (int i = 0; i < n->nassigns; i++) {
        char *eq = strchr(assigns[i], '=');
        *eq = 0;
        Var *v = findvar(assigns[i]);
        if (old) old[i] = (struct Old){xstrdup(assigns[i]), v && v->value ? xstrdup(v->value) : NULL, v ? v->flags : 0, v != NULL};
        if (setvar(assigns[i], eq + 1, keep ? 0 : V_EXPORT)) {
            if (!w.n || special) shell_error("assignment to read-only variable");
            sh.status = 1; goto done;
        }
        *eq = '=';
    }
    if (!w.n) {
        int mark = nsaves;
        int bad = apply_redirs(n->redir, 1);
        restore_redirs(mark);
        sh.status = bad ? 1 : sh.subst_ran ? sh.substatus : 0;
        goto done;
    }
    if (!fn && !b) {
        pid_t p = dofork();
        if (!p) {
            for (int s = 1; s < NSIG; s++) if (sh.trap[s] && *sh.trap[s]) signal(s, SIG_DFL);
            if (apply_redirs(n->redir, 0)) _exit(1);
            exec_external(w.v);
        }
        sh.status = wait_for(p);
    } else {
        int mark = nsaves;
        if (apply_redirs(n->redir, 1)) {
            restore_redirs(mark);
            sh.status = 1;
            if (special && !sh.opt_i) do_exit(1);
            goto done;
        }
        if (fn) call_function(fn, w.n, w.v);
        else {
            sh.status = b(w.n, w.v);
            if (fflush(stdout)) { fprintf(stderr, "sh: %s: write error\n", w.v[0]); clearerr(stdout); sh.status = 1; }
        }
        /* exec with only redirections keeps them */
        if (b && !strcmp(w.v[0], "exec")) { while (nsaves > mark) { nsaves--; if (saves[nsaves].saved >= 0) close(saves[nsaves].saved); } }
        else restore_redirs(mark);
    }
done:
    for (int i = 0; old && i < n->nassigns; i++) {
        Var *v = findvar(old[i].name);
        if (v) v->flags = 0;
        if (!old[i].existed) unsetvar(old[i].name);
        else {
            if (old[i].value) setvar(old[i].name, old[i].value, 0); else { unsetvar(old[i].name); setvar(old[i].name, NULL, 0); }
            findvar(old[i].name)->flags = old[i].flags;
        }
        free(old[i].name); free(old[i].value);
    }
    free(old);
    for (int i = 0; i < n->nassigns; i++) free(assigns[i]);
    free(assigns);
    for (int i = 0; i < w.n; i++) free(w.v[i]);
    free(w.v);
}

static void pipeline(Node *n) {
    Node *parts[256]; int np = 0;
    Node *k = n;
    while (k->type == N_PIPE && np < 254) { parts[np++] = k->b; k = k->a; }
    parts[np++] = k;
    pid_t pids[256];
    int in = -1, got = 0;
    for (int i = np - 1; i >= 0; i--) {
        int fd[2] = {-1, -1};
        if (i && pipe(fd)) shell_error("pipe: %s", strerror(errno));
        pid_t p = dofork();
        if (!p) {
            if (in >= 0 && in != 0) { dup2(in, 0); close(in); }
            if (i) { close(fd[0]); if (fd[1] != 1) { dup2(fd[1], 1); close(fd[1]); } }
            in_child(parts[i]);
        }
        pids[got++] = p;
        if (in >= 0) close(in);
        if (i) close(fd[1]);
        in = fd[0];
    }
    for (int i = 0; i < got; i++) sh.status = wait_for(pids[i]);
}

/* consume one level of a pending break or continue; returns 1 if the loop must stop */
static int loop_control(void) {
    if (sh.ret) return 1;
    if (sh.brk) { sh.brk--; return 1; }
    if (sh.cont) { if (--sh.cont) return 1; }
    return 0;
}
void run_node(Node *n) {
    if (!n || sh.brk || sh.cont || sh.ret) return;
    run_traps();
    int mark = nsaves;
    if (n->type >= N_SUB && n->type <= N_CASE && n->redir) {
        if (apply_redirs(n->redir, 1)) { restore_redirs(mark); sh.status = 1; errexit(); return; }
    }
    switch (n->type) {
    case N_CMD:
        if (sh.opt_n) return;
        simple(n);
        errexit();
        break;
    case N_PIPE: if (sh.opt_n) return; pipeline(n); errexit(); break;
    case N_AND: case N_OR:
        sh.noerrexit++; run_node(n->a); sh.noerrexit--;
        if ((sh.status == 0) == (n->type == N_AND)) run_node(n->b);
        break;
    case N_NOT: sh.noerrexit++; run_node(n->a); sh.noerrexit--; sh.status = !sh.status; break;
    case N_SEQ: run_node(n->a); run_node(n->b); break;
    case N_BG: {
        pid_t p = dofork();
        if (!p) {
            if (sh.opt_m) setpgid(0, 0);
            else {
                signal(SIGINT, SIG_IGN); signal(SIGQUIT, SIG_IGN);
                int null = open("/dev/null", O_RDONLY);
                if (null > 0) { dup2(null, 0); close(null); }
            }
            in_child(n->a);
        }
        sh.bgpid = p;
        add_job(p, n->a->type == N_CMD && n->a->nwords ? n->a->words[0] : "job");
        sh.status = 0;
        break;
    }
    case N_SUB: {
        pid_t p = dofork();
        if (!p) in_child(n->a);
        sh.status = wait_for(p);
        errexit();
        break;
    }
    case N_GROUP: run_node(n->a); break;
    case N_IF:
        sh.noerrexit++; run_node(n->a); sh.noerrexit--;
        if (sh.ret || sh.brk || sh.cont) break;
        if (!sh.status) run_node(n->b);
        else if (n->c) run_node(n->c);
        else sh.status = 0;
        break;
    case N_WHILE: case N_UNTIL: {
        int last = 0;
        sh.loops++;
        for (;;) {
            sh.noerrexit++; run_node(n->a); sh.noerrexit--;
            if (sh.brk || sh.cont || sh.ret) { if (loop_control()) break; continue; }
            if ((sh.status == 0) != (n->type == N_WHILE)) break;
            run_node(n->b);
            last = sh.status;
            if (loop_control()) break;
        }
        sh.loops--;
        if (!sh.ret) sh.status = last;
        break;
    }
    case N_FOR: {
        Strs w = {0};
        if (n->has_in) for (int i = 0; i < n->nwords; i++) expand_fields(n->words[i], &w);
        else for (int i = 0; i < sh.npos; i++) strs_add(&w, xstrdup(sh.pos[i]));
        sh.status = 0;
        sh.loops++;
        for (int i = 0; i < w.n; i++) {
            if (setvar(n->name, w.v[i], 0)) shell_error("%s: read-only", n->name);
            run_node(n->a);
            if (loop_control()) break;
        }
        sh.loops--;
        for (int i = 0; i < w.n; i++) free(w.v[i]);
        free(w.v);
        break;
    }
    case N_CASE: {
        char *word = expand_string(n->name, 0);
        int run = 0;
        sh.status = 0;
        for (Case *c = n->cases; c; c = c->next) {
            for (int i = 0; !run && i < c->npat; i++) {
                char *p = expand_pattern(c->pat[i]);
                if (!fnmatch(p, word, 0)) run = 1;
                free(p);
            }
            if (run) {
                if (c->body->type != N_CMD || c->body->nwords || c->body->nassigns || c->body->redir) run_node(c->body);
                if (!c->fall) break;
            }
        }
        free(word);
        break;
    }
    case N_FUNC: define_function(n->name, n->a); sh.status = 0; break;
    }
    if (nsaves > mark) restore_redirs(mark);
}

void run_parser(Parser *p, int interactive) {
    sigjmp_buf env, *outer = sh.onerror;
    int mark = nsaves;
    if (interactive) {
        if (sigsetjmp(env, 1)) {
            restore_redirs(mark);
            sh.loops = sh.funcs = sh.dots = sh.noerrexit = sh.brk = sh.cont = sh.ret = 0;
        }
        sh.onerror = &env;
    }
    for (;;) {
        Node *n = NULL;
        if (interactive) reap_jobs();
        int r = parser_next(p, &n);
        if (!r) break;
        if (r < 0) { sh.status = 2; if (interactive) continue; do_exit(2); }
        run_node(n);
        run_traps();
        if (sh.ret) break;
    }
    sh.onerror = outer;
}
void run_string(const char *text) {
    Parser *p = parser_new(text);
    Node *n;
    int r, any = 0;
    while ((r = parser_next(p, &n)) > 0) {
        any = 1;
        run_node(n);
        if (sh.ret || sh.brk || sh.cont) break;
    }
    if (r < 0) shell_error("syntax error in command string");
    if (!any) sh.status = 0;
    parser_free(p);
}
