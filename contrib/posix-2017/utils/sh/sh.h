/* POSIX shell: shared declarations. */
#ifndef P17_SH_H
#define P17_SH_H
#include "../common.h"
#include <setjmp.h>
#include <glob.h>
#include <sys/resource.h>
#include <sys/times.h>

typedef struct Node Node;
typedef struct Redir { int fd, op; char *word; char *here; int quoted; struct Redir *next; } Redir;
enum { R_IN, R_OUT, R_APPEND, R_DUPIN, R_DUPOUT, R_RDWR, R_CLOBBER, R_HERE };
enum { N_CMD, N_PIPE, N_AND, N_OR, N_SEQ, N_BG, N_NOT, N_SUB, N_GROUP, N_IF, N_WHILE, N_UNTIL, N_FOR, N_CASE, N_FUNC };
typedef struct Case { char **pat; int npat; Node *body; int fall; struct Case *next; } Case;
struct Node {
    int type;
    char **words; int nwords;          /* command words, for list */
    char **assigns; int nassigns;
    Redir *redir;
    Node *a, *b, *c;                   /* children */
    char *name; int has_in;
    Case *cases;
};

/* parse.c */
typedef struct Parser Parser;
Parser *parser_new(const char *text);
Parser *parser_file(FILE *f, int interactive);
int parser_next(Parser *p, Node **out);        /* 1 command, 0 end, -1 syntax error */
const char *parser_skip_subst(const char *s);  /* s points after "$(": returns the closing ')' */
void parser_free(Parser *p);

/* vars.c */
typedef struct Var { char *name, *value; int flags; struct Var *next; } Var;
enum { V_EXPORT = 1, V_READONLY = 2 };
const char *getvar(const char *name);
Var *findvar(const char *name);
int setvar(const char *name, const char *value, int flags);
void unsetvar(const char *name);
char **environment(void);
void import_environment(void);
Var *all_vars(void);
void quote_print(const char *s);

/* expand.c */
typedef struct Strs { char **v; int n, cap; } Strs;
void strs_add(Strs *s, char *w);
void expand_fields(const char *word, Strs *out);   /* full expansion with splitting and globbing */
char *expand_string(const char *word, int assign); /* no splitting */
char *expand_pattern(const char *word);            /* quoted characters escaped for fnmatch */
char *expand_heredoc(const char *body);
long long arith(const char *expr);

/* exec.c */
void run_node(Node *n);
void run_string(const char *text);
void run_parser(Parser *p, int interactive);
char *command_substitution(const char *text);
char *find_in_path(const char *name);
void do_exit(int code);
void shell_error(const char *fmt, ...);        /* abandon the current command */
void run_traps(void);
int apply_redirs(Redir *r, int save);
void restore_redirs(int mark);

/* builtins.c */
typedef int (*Builtin)(int argc, char **argv);
Builtin find_builtin(const char *name, int *special);
const char *find_alias(const char *name);
Node *find_function(const char *name);
void define_function(const char *name, Node *body);
void remove_function(const char *name);
void add_job(pid_t pid, const char *text);
void reap_jobs(void);

/* global shell state */
typedef struct Shell {
    char **pos; int npos; char *arg0;
    int status, substatus, subst_ran;
    int opt_a, opt_b, opt_C, opt_e, opt_f, opt_h, opt_m, opt_n, opt_u, opt_v, opt_x, opt_i;
    int brk, cont, ret;                /* pending break/continue levels, pending return */
    int loops, funcs, dots;
    int noerrexit;                     /* inside a condition: set -e does not apply */
    int subshell;
    pid_t pid, bgpid;
    char *trap[NSIG];
    sigjmp_buf *onerror;
} Shell;
extern Shell sh;
extern volatile sig_atomic_t sig_pending[NSIG];
#endif
