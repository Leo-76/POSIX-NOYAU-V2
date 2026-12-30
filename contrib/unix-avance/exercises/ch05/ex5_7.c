/* Ex. 5.7: fmemopen built on stream hooks (fopencookie, glibc's funopen) */
#include "apue.h"
struct mem { char *buf; size_t size, len, pos; int append; };

static ssize_t m_read(void *c, char *out, size_t n)
{
    struct mem *m = c;
    size_t avail = m->pos < m->len ? m->len - m->pos : 0;
    if (n > avail) n = avail;
    memcpy(out, m->buf + m->pos, n);
    m->pos += n;
    return (ssize_t)n;
}
static ssize_t m_write(void *c, const char *in, size_t n)
{
    struct mem *m = c;
    if (m->append) m->pos = m->len;
    size_t room = m->pos < m->size ? m->size - m->pos : 0;
    if (n > room) n = room;
    memcpy(m->buf + m->pos, in, n);
    m->pos += n;
    if (m->pos > m->len) {
        m->len = m->pos;
        if (m->len < m->size) m->buf[m->len] = 0;
    }
    if (n == 0) errno = ENOSPC;
    return (ssize_t)n;          /* 0 tells stdio the write failed */
}
static int m_seek(void *c, off64_t *off, int whence)
{
    struct mem *m = c;
    off64_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? (off64_t)m->pos : (off64_t)m->len;
    if (base + *off < 0 || base + *off > (off64_t)m->size) { errno = EINVAL; return -1; }
    m->pos = (size_t)(*off = base + *off);
    return 0;
}
static int m_close(void *c) { free(c); return 0; }

static FILE *my_fmemopen(char *buf, size_t size, const char *type)
{
    struct mem *m = calloc(1, sizeof *m);
    if (m == NULL || buf == NULL || size == 0) { free(m); errno = EINVAL; return NULL; }
    m->buf = buf;
    m->size = size;
    if (type[0] == 'r')
        m->len = size;
    else if (type[0] == 'w')
        buf[0] = 0;
    else {
        m->len = strnlen(buf, size);
        m->pos = m->len;
        m->append = 1;
    }
    cookie_io_functions_t io = { m_read, m_write, m_seek, m_close };
    FILE *fp = fopencookie(m, type, io);
    if (fp == NULL) free(m);
    return fp;
}
int main(void)
{
    char buf[32], line[32];
    FILE *fp = my_fmemopen(buf, sizeof buf, "w+");
    if (fp == NULL) err_sys("fmemopen");
    fputs("hello memory", fp);
    rewind(fp);
    if (fgets(line, sizeof line, fp) == NULL) err_sys("fgets");
    printf("read back: %s\n", line);
    fclose(fp);
    return 0;
}
