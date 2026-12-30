/* Recursive remove and copy shared by rm, cp and mv. */
#include "common.h"
__attribute__((unused)) static char *join(const char *a, const char *b) {
    size_t n = strlen(a);
    char *r = xrealloc(NULL, n + strlen(b) + 2);
    sprintf(r, "%s%s%s", a, n && a[n - 1] == '/' ? "" : "/", b);
    return r;
}
__attribute__((unused)) static const char *last(const char *p) {
    static char buf[PATH_MAX];
    snprintf(buf, sizeof buf, "%s", p);
    size_t n = strlen(buf);
    while (n > 1 && buf[n - 1] == '/') buf[--n] = 0;
    char *s = strrchr(buf, '/');
    return s && s[1] ? s + 1 : buf;
}
__attribute__((unused)) static int yes(const char *what, const char *p) {
    fprintf(stderr, "%s: %s '%s'? ", prog, what, p);
    int c = getchar(), r = c == 'y' || c == 'Y';
    while (c != '\n' && c != EOF) c = getchar();
    return r;
}
/* directory descriptors are used so that deep trees and symlink swaps are handled safely */
__attribute__((unused)) static void removeat(int dfd, const char *name, const char *shown, int force, int ask, int recurse) {
    struct stat st;
    if (fstatat(dfd, name, &st, AT_SYMLINK_NOFOLLOW)) { if (!(force && errno == ENOENT)) warn(shown); return; }
    int prompt = !force && (ask || (!S_ISLNK(st.st_mode) && faccessat(dfd, name, W_OK, 0) && isatty(0)));
    if (S_ISDIR(st.st_mode)) {
        if (!recurse) { errno = EISDIR; warn(shown); return; }
        if (prompt && !yes("descend into", shown)) return;
        int fd = openat(dfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
        DIR *d = fd < 0 ? NULL : fdopendir(fd);
        if (!d) { warn(shown); if (fd >= 0) close(fd); return; }
        for (struct dirent *e; (e = readdir(d));) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char *s = join(shown, e->d_name);
            removeat(dirfd(d), e->d_name, s, force, ask, recurse);
            free(s);
        }
        closedir(d);
        if (ask && !yes("remove directory", shown)) return;
        if (unlinkat(dfd, name, AT_REMOVEDIR)) warn(shown);
    } else {
        if (prompt && !yes("remove", shown)) return;
        if (unlinkat(dfd, name, 0) && !(force && errno == ENOENT)) warn(shown);
    }
}
struct copyopt { int recurse, preserve, interactive, force, follow; };
__attribute__((unused)) static int copy(const char *src, const char *dst, const struct copyopt *o, int top) {
    struct stat s, d;
    if ((o->follow == 2 || (o->follow == 1 && top) ? stat : lstat)(src, &s)) { warn(src); return -1; }
    int exists = !lstat(dst, &d);
    if (exists && s.st_dev == d.st_dev && s.st_ino == d.st_ino) { fprintf(stderr, "%s: %s and %s are the same file\n", prog, src, dst); status = 1; return -1; }
    int failed = 0;
    if (S_ISDIR(s.st_mode)) {
        if (!o->recurse) { errno = EISDIR; warn(src); return -1; }
        if (exists && !S_ISDIR(d.st_mode)) { errno = ENOTDIR; warn(dst); return -1; }
        if (!exists && mkdir(dst, (s.st_mode & 0777) | S_IRWXU)) { warn(dst); return -1; }
        struct stat made;
        if (stat(dst, &made)) { warn(dst); return -1; }
        DIR *dir = opendir(src);
        if (!dir) { warn(src); return -1; }
        for (struct dirent *e; (e = readdir(dir));) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char *a = join(src, e->d_name), *b = join(dst, e->d_name);
            struct stat child;
            if (!lstat(a, &child) && child.st_dev == made.st_dev && child.st_ino == made.st_ino) {
                fprintf(stderr, "%s: cannot copy a directory into itself\n", prog); status = 1; failed = 1;
            } else failed |= copy(a, b, o, 0) != 0;
            free(a); free(b);
        }
        closedir(dir);
        if (!exists && !o->preserve) { mode_t m = umask(0); umask(m); chmod(dst, s.st_mode & 0777 & ~m); }
    } else {
        if (exists && o->interactive && !yes("overwrite", dst)) return 0;
        if (S_ISREG(s.st_mode) || (!o->recurse && !S_ISLNK(s.st_mode))) {
            int in = open(src, O_RDONLY);
            if (in < 0) { warn(src); return -1; }
            int out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, s.st_mode & 0777);
            if (out < 0 && o->force && !unlink(dst)) out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, s.st_mode & 0777);
            if (out < 0) { warn(dst); close(in); return -1; }
            char buf[65536]; ssize_t n;
            while ((n = read(in, buf, sizeof buf)) > 0)
                for (ssize_t off = 0; off < n;) { ssize_t w = write(out, buf + off, (size_t)(n - off)); if (w < 0) { warn(dst); n = -2; break; } off += w; }
            if (n == -1) warn(src);
            failed = n < 0;
            close(in);
            if (close(out)) { warn(dst); failed = 1; }
        } else {
            if (exists && unlink(dst)) { warn(dst); return -1; }
            if (S_ISLNK(s.st_mode)) {
                char t[PATH_MAX]; ssize_t n = readlink(src, t, sizeof t - 1);
                if (n < 0 || (t[n] = 0, symlink(t, dst))) { warn(dst); return -1; }
            } else if (mknod(dst, s.st_mode, s.st_rdev)) { warn(dst); return -1; }
        }
    }
    if (o->preserve && !failed) {
        struct timespec t[2] = {s.st_atim, s.st_mtim};
        if (utimensat(AT_FDCWD, dst, t, AT_SYMLINK_NOFOLLOW)) warn(dst);
        mode_t m = s.st_mode & 07777;
        if (lchown(dst, s.st_uid, s.st_gid)) m &= ~(mode_t)(S_ISUID | S_ISGID);
        if (!S_ISLNK(s.st_mode) && chmod(dst, m)) warn(dst);
    }
    return failed ? -1 : 0;
}
