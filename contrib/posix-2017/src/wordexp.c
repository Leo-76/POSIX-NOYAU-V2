/* wordexp: the words are expanded by /bin/sh, after checking what the flags forbid. */
#include <errno.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wordexp.h>
extern char **environ;
/* reject unquoted shell operators, and command substitution under WRDE_NOCMD */
static int check(const char *s, int nocmd) {
    int single = 0, dbl = 0, depth = 0;
    char stack[64];                               /* open ${ } and $(( )) */
    for (; *s; s++) {
        char c = *s;
        if (single) { if (c == '\'') single = 0; continue; }
        if (c == '\\') { if (s[1]) s++; continue; }
        if (c == '\'' && !dbl) { single = 1; continue; }
        if (c == '"') { dbl = !dbl; continue; }
        if (c == '`') { if (nocmd) return WRDE_CMDSUB; for (s++; *s && *s != '`'; s++) if (*s == '\\' && s[1]) s++; if (!*s) return WRDE_SYNTAX; continue; }
        if (c == '$' && s[1] == '(' && s[2] == '(') { if (depth < 64) stack[depth++] = ')'; s += 2; continue; }
        if (c == '$' && s[1] == '(') {
            if (nocmd) return WRDE_CMDSUB;
            int n = 1;
            for (s += 2; *s && n; s++) { if (*s == '(') n++; else if (*s == ')') n--; else if (*s == '\'') { while (s[1] && s[1] != '\'') s++; if (s[1]) s++; } }
            if (n) return WRDE_SYNTAX;
            s--;
            continue;
        }
        if (c == '$' && s[1] == '{') { if (depth < 64) stack[depth++] = '}'; s++; continue; }
        if (depth && stack[depth - 1] == '}' && c == '}') { depth--; continue; }
        if (depth && stack[depth - 1] == ')') { if (c == '(') { if (depth < 64) stack[depth++] = ')'; } else if (c == ')') { depth--; if (depth == 0 || stack[depth - 1] != ')') { if (s[1] == ')') s++; else return WRDE_SYNTAX; } } continue; }
        if (!dbl && !depth && strchr("|&;<>(){}\n", c)) return WRDE_BADCHAR;
    }
    return single || dbl || depth ? WRDE_SYNTAX : 0;
}
void wordfree(wordexp_t *we) {
    if (!we->we_wordv) return;
    for (size_t i = 0; i < we->we_wordc; i++) free(we->we_wordv[we->we_offs + i]);
    free(we->we_wordv);
    we->we_wordv = NULL;
    we->we_wordc = 0;
}
int wordexp(const char *restrict words, wordexp_t *restrict we, int flags) {
    if (flags & WRDE_REUSE) wordfree(we);
    int rc = check(words, flags & WRDE_NOCMD);
    if (rc) return rc;
    if (!(flags & WRDE_APPEND)) { we->we_wordc = 0; we->we_wordv = NULL; if (!(flags & WRDE_DOOFFS)) we->we_offs = 0; }
    char *script = malloc(strlen(words) + 80);
    if (!script) return WRDE_NOSPACE;
    /* a marker separates a successful expansion from a failure */
    strcpy(script, flags & WRDE_UNDEF ? "set -u\n" : "");
    strcat(script, "set -- ");
    strcat(script, words);
    strcat(script, "\nprintf '%s\\0' x \"$@\"");
    int fd[2];
    if (pipe(fd)) { free(script); return WRDE_NOSPACE; }
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, fd[1], 1);
    posix_spawn_file_actions_addclose(&fa, fd[0]);
    posix_spawn_file_actions_addclose(&fa, fd[1]);
    if (!(flags & WRDE_SHOWERR)) posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", 1, 0);
    char *argv[] = {"sh", "-c", script, NULL};
    pid_t pid;
    int err = posix_spawn(&pid, "/bin/sh", &fa, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&fa);
    close(fd[1]);
    free(script);
    if (err) { close(fd[0]); return WRDE_NOSPACE; }
    char *out = NULL;
    size_t len = 0, cap = 0;
    ssize_t n = 0;
    do {
        len += (size_t)n;
        if (len + 4096 > cap) {
            char *bigger = realloc(out, cap = cap * 2 + 8192);
            if (!bigger) { free(out); close(fd[0]); waitpid(pid, NULL, 0); return WRDE_NOSPACE; }
            out = bigger;
        }
    } while ((n = read(fd[0], out + len, 4096)) > 0 || (n < 0 && errno == EINTR && (n = 0, 1)));
    close(fd[0]);
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    if (!WIFEXITED(status) || WEXITSTATUS(status) || len < 2) { free(out); return flags & WRDE_UNDEF ? WRDE_BADVAL : WRDE_SYNTAX; }
    size_t offs = flags & WRDE_DOOFFS ? we->we_offs : 0;
    int result = 0;
    for (char *p = out + 2; p < out + len; p += strlen(p) + 1) {
        char **v = realloc(we->we_wordv, (offs + we->we_wordc + 2) * sizeof *v);
        if (!v) { result = WRDE_NOSPACE; break; }
        if (!we->we_wordv) for (size_t i = 0; i < offs; i++) v[i] = NULL;
        we->we_wordv = v;
        if (!(v[offs + we->we_wordc] = strdup(p))) { result = WRDE_NOSPACE; break; }
        v[offs + ++we->we_wordc] = NULL;
    }
    if (!result && !we->we_wordv) {
        we->we_wordv = calloc(offs + 1, sizeof *we->we_wordv);
        if (!we->we_wordv) result = WRDE_NOSPACE;
    }
    free(out);
    return result;
}
