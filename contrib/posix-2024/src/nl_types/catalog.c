/* Message catalogs. A catalog is a gencat *source* file ($set, then numbered
 * messages), read directly; the catalog format is implementation-defined. */
#include <errno.h>
#include <limits.h>
#include <nl_types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "px_nl_types.h"

struct message {
    int set, id;
    char *text;
};

struct catalog {
    struct message *list;
    size_t count, size;
};

static void release(struct catalog *c)
{
    for (size_t i = 0; i < c->count; i++)
        free(c->list[i].text);
    free(c->list);
    free(c);
}

/* Expands the escapes and removes the quote character in place. */
static void unescape(char *s, int quote)
{
    char *out = s;

    if (quote != 0 && *s == quote)
        s++;
    while (*s != '\0' && !(quote != 0 && *s == quote)) {
        if (*s != '\\') {
            *out++ = *s++;
            continue;
        }
        s++;
        switch (*s) {
        case 'n': *out++ = '\n'; s++; break;
        case 't': *out++ = '\t'; s++; break;
        case 'v': *out++ = '\v'; s++; break;
        case 'b': *out++ = '\b'; s++; break;
        case 'r': *out++ = '\r'; s++; break;
        case 'f': *out++ = '\f'; s++; break;
        default:
            if (*s >= '0' && *s <= '7') {
                int v = 0;

                for (int i = 0; i < 3 && *s >= '0' && *s <= '7'; i++)
                    v = v * 8 + *s++ - '0';
                *out++ = (char)v;
            } else if (*s != '\0') {
                *out++ = *s++;
            }
        }
    }
    *out = '\0';
}

static int add(struct catalog *c, int set, int id, const char *text)
{
    if (c->count == c->size) {
        size_t size = c->size != 0 ? c->size * 2 : 16;
        struct message *grown = realloc(c->list, size * sizeof *grown);

        if (grown == NULL)
            return -1;
        c->list = grown;
        c->size = size;
    }
    c->list[c->count] = (struct message){set, id, strdup(text)};
    return c->list[c->count].text != NULL ? (c->count++, 0) : -1;
}

nl_catd px_catopen(const char *name, int flag)
{
    struct catalog *c;
    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    int set = NL_SETD, quote = 0;
    FILE *f;

    (void)flag;
    f = fopen(name, "re");
    if (f == NULL)
        return (nl_catd)-1;
    c = calloc(1, sizeof *c);
    while (c != NULL && (n = getline(&line, &cap, f)) > 0) {
        char *end;
        long id;

        if (line[n - 1] == '\n')
            line[--n] = '\0';
        if (strncmp(line, "$set", 4) == 0) {
            set = (int)strtol(line + 4, NULL, 10);
        } else if (strncmp(line, "$quote", 6) == 0) {
            quote = line[6] != '\0' ? (unsigned char)line[7] : 0;
        } else if (*line >= '0' && *line <= '9') {
            id = strtol(line, &end, 10);
            if ((*end != ' ' && *end != '\t') || id <= 0 || id > INT_MAX)
                continue;
            unescape(end + 1, quote);
            if (add(c, set, (int)id, end + 1) != 0) {
                release(c);
                c = NULL;
            }
        }
    }
    free(line);
    fclose(f);
    if (c == NULL) {
        errno = ENOMEM;
        return (nl_catd)-1;
    }
    return (nl_catd)c;
}

char *px_catgets(nl_catd catd, int set, int id, const char *fallback)
{
    struct catalog *c = (struct catalog *)catd;

    if (catd == (nl_catd)-1) {
        errno = EBADF;
        return (char *)fallback;
    }
    for (size_t i = c->count; i-- > 0; )
        if (c->list[i].set == set && c->list[i].id == id)
            return c->list[i].text;
    errno = ENOMSG;
    return (char *)fallback;
}

int px_catclose(nl_catd catd)
{
    if (catd == (nl_catd)-1) {
        errno = EBADF;
        return -1;
    }
    release((struct catalog *)catd);
    return 0;
}
