/* /etc/passwd parsing shared by <pwd.h>. NSS sources (LDAP...) are not consulted. */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "parse.h"

int px_pw_next(FILE *f, struct passwd *out, char *buf, size_t size)
{
    for (;;) {
        char *field[7], *p = buf, *end;
        long start = ftell(f);
        int n = 0;

        if (size < 2)
            return ERANGE;
        if (fgets(buf, (int)size, f) == NULL)
            return ferror(f) ? EIO : ENOENT;
        if (strchr(buf, '\n') == NULL && !feof(f)) {
            fseek(f, start, SEEK_SET);
            return ERANGE;
        }
        buf[strcspn(buf, "\n")] = '\0';
        if (*buf == '#' || *buf == '\0')
            continue;
        while (n < 7) {
            field[n++] = p;
            p = strchr(p, ':');
            if (p == NULL)
                break;
            *p++ = '\0';
        }
        if (n != 7)
            continue;
        out->pw_name = field[0];
        out->pw_passwd = field[1];
        out->pw_uid = (uid_t)strtoul(field[2], &end, 10);
        if (*field[2] == '\0' || *end != '\0')
            continue;
        out->pw_gid = (gid_t)strtoul(field[3], &end, 10);
        if (*field[3] == '\0' || *end != '\0')
            continue;
        out->pw_gecos = field[4];
        out->pw_dir = field[5];
        out->pw_shell = field[6];
        return 0;
    }
}

int px_pw_find(const char *name, uid_t uid, struct passwd *out, char *buf,
               size_t size, struct passwd **result)
{
    FILE *f = fopen("/etc/passwd", "re");
    int err;

    *result = NULL;
    if (f == NULL)
        return errno;
    while ((err = px_pw_next(f, out, buf, size)) == 0)
        if (name ? strcmp(out->pw_name, name) == 0 : out->pw_uid == uid) {
            *result = out;
            break;
        }
    fclose(f);
    return err == ENOENT ? 0 : err;
}

struct passwd *px_pw_static(const char *name, uid_t uid)
{
    static struct passwd entry;
    static char *buf;
    static size_t size = 1024;
    struct passwd *result;
    int err;

    for (;;) {
        char *grown = realloc(buf, size);

        if (grown == NULL)
            return NULL;
        buf = grown;
        err = px_pw_find(name, uid, &entry, buf, size, &result);
        if (err != ERANGE)
            break;
        size *= 2;
    }
    if (err != 0)
        errno = err;
    return result;
}
