/* /etc/group parsing shared by <grp.h>. */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "parse.h"

int px_gr_next(FILE *f, struct group *out, char *buf, size_t size)
{
    for (;;) {
        char *p = buf, *gid, *members, *end, **list;
        long start = ftell(f);
        size_t used, pad, count = 0, max;

        if (size < 2)
            return ERANGE;
        if (fgets(buf, (int)size, f) == NULL)
            return ferror(f) ? EIO : ENOENT;
        if (strchr(buf, '\n') == NULL && !feof(f)) {
            fseek(f, start, SEEK_SET);
            return ERANGE;
        }
        used = strlen(buf) + 1;
        buf[strcspn(buf, "\n")] = '\0';
        if (*buf == '#' || *buf == '\0')
            continue;
        out->gr_name = p;
        if ((p = strchr(p, ':')) == NULL)
            continue;
        *p++ = '\0';
        out->gr_passwd = p;
        if ((p = strchr(p, ':')) == NULL)
            continue;
        *p++ = '\0';
        gid = p;
        if ((p = strchr(p, ':')) == NULL)
            continue;
        *p++ = '\0';
        members = p;
        out->gr_gid = (gid_t)strtoul(gid, &end, 10);
        if (*gid == '\0' || *end != '\0')
            continue;
        /* the member pointer array goes after the line, suitably aligned */
        pad = (sizeof(char *) - (uintptr_t)(buf + used) % sizeof(char *)) % sizeof(char *);
        if (used + pad + sizeof(char *) > size) {
            fseek(f, start, SEEK_SET);
            return ERANGE;
        }
        list = (char **)(void *)(buf + used + pad);
        max = (size - used - pad) / sizeof(char *);
        while (*members != '\0') {
            if (count + 1 >= max) {
                fseek(f, start, SEEK_SET);
                return ERANGE;
            }
            list[count++] = members;
            members += strcspn(members, ",");
            if (*members != '\0')
                *members++ = '\0';
        }
        list[count] = NULL;
        out->gr_mem = list;
        return 0;
    }
}

int px_gr_find(const char *name, gid_t gid, struct group *out, char *buf,
               size_t size, struct group **result)
{
    FILE *f = fopen("/etc/group", "re");
    int err;

    *result = NULL;
    if (f == NULL)
        return errno;
    while ((err = px_gr_next(f, out, buf, size)) == 0)
        if (name ? strcmp(out->gr_name, name) == 0 : out->gr_gid == gid) {
            *result = out;
            break;
        }
    fclose(f);
    return err == ENOENT ? 0 : err;
}

struct group *px_gr_static(const char *name, gid_t gid)
{
    static struct group entry;
    static char *buf;
    static size_t size = 1024;
    struct group *result;
    int err;

    for (;;) {
        char *grown = realloc(buf, size);

        if (grown == NULL)
            return NULL;
        buf = grown;
        err = px_gr_find(name, gid, &entry, buf, size, &result);
        if (err != ERANGE)
            break;
        size *= 2;
    }
    if (err != 0)
        errno = err;
    return result;
}
