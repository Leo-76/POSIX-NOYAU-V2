/* <libintl.h>. Only the C locale exists, where messages are never translated:
 * the domain bookkeeping is kept and the original strings are returned. */
#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include "px_libintl.h"

static char *current;

struct binding {
    struct binding *next;
    char *domain, *dir, *codeset;
};

static struct binding *bindings;

char *px_textdomain(const char *domain)
{
    if (domain != NULL) {
        char *copy = *domain == '\0' || strcmp(domain, "messages") == 0 ? NULL : strdup(domain);

        if (copy == NULL && *domain != '\0' && strcmp(domain, "messages") != 0)
            return NULL;
        free(current);
        current = copy;
    }
    return current != NULL ? current : "messages";
}

static struct binding *binding(const char *domain, int create)
{
    struct binding *b;

    for (b = bindings; b != NULL; b = b->next)
        if (strcmp(b->domain, domain) == 0)
            return b;
    if (!create || (b = calloc(1, sizeof *b)) == NULL)
        return NULL;
    b->domain = strdup(domain);
    if (b->domain == NULL) {
        free(b);
        return NULL;
    }
    b->next = bindings;
    bindings = b;
    return b;
}

static char *bind_value(const char *domain, const char *value, int codeset)
{
    struct binding *b;
    char **field, *copy;

    if (domain == NULL || *domain == '\0') {
        errno = EINVAL;
        return NULL;
    }
    b = binding(domain, value != NULL);
    if (b == NULL)
        return value == NULL && !codeset ? "/usr/share/locale" : NULL;
    field = codeset ? &b->codeset : &b->dir;
    if (value != NULL) {
        copy = strdup(value);
        if (copy == NULL)
            return NULL;
        free(*field);
        *field = copy;
    }
    if (*field == NULL)
        return codeset ? NULL : "/usr/share/locale";
    return *field;
}

char *px_bindtextdomain(const char *domain, const char *dir)
{
    return bind_value(domain, dir, 0);
}

char *px_bind_textdomain_codeset(const char *domain, const char *codeset)
{
    return bind_value(domain, codeset, 1);
}

/* The Germanic plural rule of the C locale. */
static char *choose(const char *one, const char *many, unsigned long n)
{
    return (char *)(n == 1 ? one : many);
}

char *px_gettext(const char *id) { return (char *)id; }
char *px_dgettext(const char *domain, const char *id) { (void)domain; return (char *)id; }

char *px_dcgettext(const char *domain, const char *id, int category)
{
    (void)domain;
    (void)category;
    return (char *)id;
}

char *px_ngettext(const char *one, const char *many, unsigned long n)
{
    return choose(one, many, n);
}

char *px_dngettext(const char *domain, const char *one, const char *many, unsigned long n)
{
    (void)domain;
    return choose(one, many, n);
}

char *px_dcngettext(const char *domain, const char *one, const char *many, unsigned long n, int category)
{
    (void)domain;
    (void)category;
    return choose(one, many, n);
}

char *px_gettext_l(const char *id, locale_t loc) { (void)loc; return (char *)id; }

char *px_dgettext_l(const char *domain, const char *id, locale_t loc)
{
    (void)domain;
    (void)loc;
    return (char *)id;
}

char *px_dcgettext_l(const char *domain, const char *id, int category, locale_t loc)
{
    (void)domain;
    (void)category;
    (void)loc;
    return (char *)id;
}

char *px_ngettext_l(const char *one, const char *many, unsigned long n, locale_t loc)
{
    (void)loc;
    return choose(one, many, n);
}

char *px_dngettext_l(const char *domain, const char *one, const char *many, unsigned long n, locale_t loc)
{
    (void)domain;
    (void)loc;
    return choose(one, many, n);
}

char *px_dcngettext_l(const char *domain, const char *one, const char *many, unsigned long n,
                      int category, locale_t loc)
{
    (void)domain;
    (void)category;
    (void)loc;
    return choose(one, many, n);
}
