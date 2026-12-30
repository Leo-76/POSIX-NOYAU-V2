/* wordexp - POSIX.1-2024, <wordexp.h>.
 * The words are expanded by /bin/sh, after checking the unquoted characters.
 * With WRDE_NOCMD every construct that could run a command is refused,
 * including arithmetic expansion, whose operands a shell may evaluate. */
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wordexp.h>
#include "px_spawn.h"
#include "px_wordexp.h"

extern char **environ;

/* ${NAME}, ${#NAME} or ${NAME op word} with op among - = ? + # % */
static int simple_parameter(const char *p)
{
    p += *p == '#';
    if (strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789", *p) == NULL || *p == '\0')
        return 0;
    while (*p != '\0' && strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789", *p))
        p++;
    if (*p == ':')
        return p[1] != '\0' && strchr("-=?+", p[1]) != NULL;
    return *p != '\0' && strchr("}-=?+#%", *p) != NULL;
}

static int check(const char *s, int nocmd)
{
    int single = 0, dquote = 0, braces = 0, parens = 0;

    for (; *s != '\0'; s++) {
        if (single) {
            single = *s != '\'';
            continue;
        }
        if (*s == '\\') {
            if (nocmd && s[1] == '\n')
                return WRDE_CMDSUB;     /* a continuation could join "$" and "(" */
            if (s[1] != '\0')
                s++;
            continue;
        }
        if (nocmd && *s == '`')
            return WRDE_CMDSUB;
        if (*s == '$') {
            if (nocmd && s[1] == '(')
                return WRDE_CMDSUB;
            if (nocmd && (s[1] == '[' || s[1] == '\''))
                return WRDE_SYNTAX;
            if (s[1] == '{') {
                if (nocmd && !simple_parameter(s + 2))
                    return WRDE_SYNTAX;
                braces++;
                s++;
            } else if (s[1] == '(') {
                parens++;
                s++;
            }
            continue;
        }
        switch (*s) {
        case '\'':
            /* inside ${...} or $(...) quoting varies: with NOCMD keep scanning */
            if (!dquote && !(nocmd && braces > 0))
                single = 1;
            break;
        case '"':
            dquote = !dquote;
            break;
        case '}':
            if (braces > 0)
                braces--;
            else if (!dquote && parens == 0)
                return WRDE_BADCHAR;
            break;
        case '(':
            if (parens > 0)
                parens++;
            else if (!dquote && braces == 0)
                return WRDE_BADCHAR;
            break;
        case ')':
            if (parens > 0)
                parens--;
            else if (!dquote && braces == 0)
                return WRDE_BADCHAR;
            break;
        case '|': case '&': case ';': case '<': case '>': case '{': case '\n':
            if (!dquote && braces == 0 && parens == 0)
                return WRDE_BADCHAR;
            break;
        }
    }
    return single || dquote || braces || parens ? WRDE_SYNTAX : 0;
}

/* Runs the shell; *out receives its NUL separated output. */
static int expand(const char *words, int flags, char **out, size_t *len)
{
    char *argv[8];
    px_posix_spawn_file_actions_t actions;
    int argc = 0, fds[2], status = 0, error;
    char *data = NULL, *grown;
    size_t used = 0, size = 0;
    pid_t pid;

    argv[argc++] = "sh";
    if (flags & WRDE_UNDEF)
        argv[argc++] = "-u";
    argv[argc++] = "-c";
    argv[argc++] = "eval \"printf '%s\\0' x $1\"";
    argv[argc++] = "sh";
    argv[argc++] = (char *)words;
    argv[argc] = NULL;
    if (pipe(fds) != 0)
        return WRDE_NOSPACE;
    px_posix_spawn_file_actions_init(&actions);
    px_posix_spawn_file_actions_adddup2(&actions, fds[1], 1);
    if (fds[0] != 1)
        px_posix_spawn_file_actions_addclose(&actions, fds[0]);
    if (fds[1] != 1)
        px_posix_spawn_file_actions_addclose(&actions, fds[1]);
    if (!(flags & WRDE_SHOWERR))
        px_posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
    error = px_posix_spawn(&pid, "/bin/sh", &actions, NULL, argv, environ);
    px_posix_spawn_file_actions_destroy(&actions);
    close(fds[1]);
    while (error == 0) {
        ssize_t n;

        if (size - used < 512) {
            size = size * 2 + 1024;
            grown = realloc(data, size);
            if (grown == NULL) {
                error = ENOMEM;
                break;
            }
            data = grown;
        }
        n = read(fds[0], data + used, size - used);
        if (n > 0)
            used += (size_t)n;
        else if (n == 0 || errno != EINTR)
            break;
    }
    close(fds[0]);
    if (error != ENOMEM && error != 0) {
        free(data);
        return WRDE_NOSPACE;
    }
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR)
        ;
    if (error != 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        free(data);
        return error != 0 ? WRDE_NOSPACE : flags & WRDE_UNDEF ? WRDE_BADVAL : WRDE_SYNTAX;
    }
    *out = data;
    *len = used;
    return 0;
}

void px_wordfree(wordexp_t *w)
{
    if (w->we_wordv == NULL)
        return;
    for (size_t i = 0; i < w->we_wordc; i++)
        free(w->we_wordv[w->we_offs + i]);
    free(w->we_wordv);
    w->we_wordv = NULL;
    w->we_wordc = 0;
}

int px_wordexp(const char *restrict words, wordexp_t *restrict w, int flags)
{
    char *data = NULL, **list;
    size_t len = 0, offs, count, old, added = 0;
    int r;

    if (flags & WRDE_REUSE)
        px_wordfree(w);
    r = check(words, flags & WRDE_NOCMD);
    if (r != 0)
        return r;
    r = expand(words, flags, &data, &len);
    if (r != 0)
        return r;
    for (size_t i = 0; i < len; i++)
        added += data[i] == '\0';
    added = added > 0 ? added - 1 : 0;          /* the leading "x" */
    if (!(flags & WRDE_APPEND)) {
        w->we_wordc = 0;
        w->we_wordv = NULL;
        if (!(flags & WRDE_DOOFFS))
            w->we_offs = 0;
    }
    offs = w->we_offs;
    old = count = w->we_wordc;
    list = realloc(w->we_wordv, (offs + old + added + 1) * sizeof *list);
    if (list == NULL) {
        free(data);
        return WRDE_NOSPACE;
    }
    if (w->we_wordv == NULL)
        for (size_t i = 0; i < offs; i++)
            list[i] = NULL;
    w->we_wordv = list;
    for (char *p = data + 2; count < old + added; p += strlen(p) + 1) {
        list[offs + count] = strdup(p);
        if (list[offs + count] == NULL) {
            r = WRDE_NOSPACE;
            break;
        }
        count++;
    }
    list[offs + count] = NULL;
    w->we_wordc = count;
    free(data);
    return r;
}
