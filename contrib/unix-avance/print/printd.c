/*
 * Print spooler daemon: accepts jobs from print, queues them on disk, sends
 * them to the printer with IPP over HTTP (Chapter 21).
 *   printd [-d] [-c configfile]
 * Configuration lines: "listen PORT", "printer NAME HOST PORT" (up to 8, the
 * first is the default), "spool DIR", "retry SECONDS". SIGHUP rereads the
 * printer lines, SIGTERM stops. printq talks to the socket DIR/control.
 */
#include "ipp.h"
#include <arpa/inet.h>
#include <dirent.h>
#include <netdb.h>
#include <pwd.h>
#include <pthread.h>
#include <syslog.h>

struct job {
    struct job *next;
    uint32_t id;
    int busy;                   /* being sent: neither cancel nor move */
    time_t not_before;          /* retry time after a failure */
    struct printreq req;        /* kept in network order, as received */
};

static char spool[PATH_MAX - 64] = "/var/spool/apue";
static char listen_port[16] = "13000";
#define MAXPRINTER 8
struct printer {
    char name[32], host[256], port[16];
    int duplex, orient;         /* what it says it supports */
};
static struct printer printers[MAXPRINTER];
static int nprinters;
static int retry_secs = 30;
static const char *config = "/etc/printer.conf";

static struct job *head, *tail;
static uint32_t next_id = 1;
static pthread_mutex_t qlock = PTHREAD_MUTEX_INITIALIZER, cfglock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t qwait = PTHREAD_COND_INITIALIZER;

static void read_config(int startup)
{
    FILE *fp = fopen(config, "r");
    if (fp == NULL)
        log_sys("can't open %s", config);
    char line[MAXLINE], key[32], a1[256], a2[256], a3[16];
    pthread_mutex_lock(&cfglock);
    nprinters = 0;
    while (fgets(line, sizeof line, fp) != NULL) {
        int n = sscanf(line, "%31s %255s %255s %15s", key, a1, a2, a3);
        if (n < 2 || key[0] == '#')
            continue;
        if (strcmp(key, "printer") == 0) {
            if (n != 4 || strlen(a1) >= 32 || nprinters == MAXPRINTER) {
                log_msg("ignoring printer line: %s", a1);
                continue;
            }
            struct printer *p = &printers[nprinters++];
            /* until asked, assume the options are supported */
            *p = (struct printer){ .duplex = 1, .orient = 1 };
            memcpy(p->name, a1, strlen(a1) + 1);
            memcpy(p->host, a2, strlen(a2) + 1);
            memcpy(p->port, a3, strlen(a3) + 1);
        } else if (strcmp(key, "retry") == 0) {
            retry_secs = atoi(a1) > 0 ? atoi(a1) : 1;
        } else if (startup && strcmp(key, "listen") == 0) {
            snprintf(listen_port, sizeof listen_port, "%.15s", a1);
        } else if (startup && strcmp(key, "spool") == 0) {
            snprintf(spool, sizeof spool, "%s", a1);
        }
    }
    pthread_mutex_unlock(&cfglock);
    fclose(fp);
    if (nprinters == 0)
        log_quit("no printer in %s", config);
}

/* copy the named printer (empty name: the default); -1 if unknown */
static int find_printer(const char *name, struct printer *out)
{
    int rc = -1;
    pthread_mutex_lock(&cfglock);
    for (int i = 0; i < nprinters && rc < 0; i++)
        if (name[0] == 0 || strcmp(printers[i].name, name) == 0) {
            *out = printers[i];
            rc = 0;
        }
    pthread_mutex_unlock(&cfglock);
    return rc;
}

static void job_path(char *out, const char *sub, uint32_t id)
{
    snprintf(out, PATH_MAX, "%s/%s/%u", spool, sub, id);
}

static void enqueue(struct job *j)
{
    pthread_mutex_lock(&qlock);
    j->next = NULL;
    if (tail)
        tail->next = j;
    else
        head = j;
    tail = j;
    pthread_cond_signal(&qwait);
    pthread_mutex_unlock(&qlock);
}

static int by_id(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}

/* requeue, in order, the jobs that were waiting when we last stopped */
static void recover(void)
{
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/reqs", spool);
    DIR *dp = opendir(path);
    if (dp == NULL)
        log_sys("can't open %s", path);
    uint32_t *ids = NULL;
    size_t n = 0;
    struct dirent *d;
    while ((d = readdir(dp)) != NULL) {
        char *end;
        unsigned long id = strtoul(d->d_name, &end, 10);
        if (id == 0 || *end != 0)
            continue;
        ids = realloc(ids, (n + 1) * sizeof *ids);
        if (ids == NULL)
            log_sys("out of memory");
        ids[n++] = (uint32_t)id;
    }
    closedir(dp);
    if (n > 0)
        qsort(ids, n, sizeof *ids, by_id);
    for (size_t i = 0; i < n; i++) {
        struct job *j = calloc(1, sizeof *j);
        job_path(path, "reqs", ids[i]);
        int fd = open(path, O_RDONLY);
        if (j == NULL || fd < 0 || readn(fd, &j->req, sizeof j->req) != sizeof j->req) {
            log_msg("discarding unreadable job %u", ids[i]);
            unlink(path);
            free(j);
        } else {
            j->id = ids[i];
            enqueue(j);
            if (j->id >= next_id)
                next_id = j->id + 1;
        }
        if (fd >= 0)
            close(fd);
    }
    free(ids);
}

static void reply(int fd, int error, uint32_t id, const char *msg)
{
    struct printresp res;
    memset(&res, 0, sizeof res);
    res.retcode = htonl((uint32_t)error);
    res.jobid = htonl(id);
    snprintf(res.msg, sizeof res.msg, "%s", msg);
    writen(fd, &res, sizeof res);
}

/* one thread per client: data first, then the request file commits the job */
static void *client_thread(void *arg)
{
    int sock = (int)(intptr_t)arg, fd = -1, error = 0;
    pthread_detach(pthread_self());
    struct timeval tv = { 30, 0 };
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);

    struct job *j = calloc(1, sizeof *j);
    char data[PATH_MAX] = "", reqf[PATH_MAX], buf[MAXLINE];
    if (j == NULL || readn(sock, &j->req, sizeof j->req) != sizeof j->req)
        goto out;
    j->req.usernm[sizeof j->req.usernm - 1] = 0;
    j->req.jobnm[sizeof j->req.jobnm - 1] = 0;
    j->req.printer[sizeof j->req.printer - 1] = 0;
    struct printer pr;
    if (find_printer(j->req.printer, &pr) != 0) {
        reply(sock, ENODEV, 0, "no such printer");
        goto out;
    }
    memcpy(j->req.printer, pr.name, sizeof pr.name);
    pthread_mutex_lock(&qlock);
    j->id = next_id++;
    pthread_mutex_unlock(&qlock);

    job_path(data, "data", j->id);
    fd = open(data, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) {
        error = errno;
        goto fail;
    }
    for (uint32_t left = ntohl(j->req.size); left > 0; ) {
        ssize_t n = read(sock, buf, left < sizeof buf ? left : sizeof buf);
        if (n <= 0) {
            error = n < 0 ? errno : EPIPE;
            goto fail;
        }
        if (writen(fd, buf, n) != n) {
            error = errno;
            goto fail;
        }
        left -= (uint32_t)n;
    }
    close(fd);
    job_path(reqf, "reqs", j->id);
    fd = open(reqf, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0 || writen(fd, &j->req, sizeof j->req) != sizeof j->req) {
        error = errno;
        unlink(reqf);
        goto fail;
    }
    reply(sock, 0, j->id, "request accepted");
    log_msg("job %u queued for %s: %s", j->id, j->req.usernm, j->req.jobnm);
    enqueue(j);
    j = NULL;
    goto out;
fail:
    log_msg("job %u rejected: %s", j->id, strerror(error));
    reply(sock, error ? error : EIO, j->id, strerror(error));
    if (data[0])
        unlink(data);
out:
    free(j);
    if (fd >= 0)
        close(fd);
    close(sock);
    return NULL;
}

static char *put16(char *p, uint16_t v) { v = htons(v); memcpy(p, &v, 2); return p + 2; }
static char *put32(char *p, uint32_t v) { v = htonl(v); memcpy(p, &v, 4); return p + 4; }

static char *attribute(char *p, int tag, const char *name, const void *val, size_t len)
{
    *p++ = (char)tag;
    p = put16(p, (uint16_t)strlen(name));
    p = mempcpy(p, name, strlen(name));
    p = put16(p, (uint16_t)len);
    return mempcpy(p, val, len);
}
static char *text_attr(char *p, int tag, const char *name, const char *s)
{
    return attribute(p, tag, name, s, strlen(s));
}

static char *int_attr(char *p, int tag, const char *name, uint32_t v)
{
    v = htonl(v);
    return attribute(p, tag, name, &v, 4);
}

/* version, operation, request id and the attributes every request starts with */
static char *ipp_start(char *p, int op, uint32_t id, const struct printer *pr)
{
    char uri[320];
    *p++ = 1;                   /* IPP 1.1 */
    *p++ = 1;
    p = put16(p, (uint16_t)op);
    p = put32(p, id);
    *p++ = TAG_OPERATION_ATTR;
    p = text_attr(p, TAG_CHARSET, "attributes-charset", "utf-8");
    p = text_attr(p, TAG_LANGUAGE, "attributes-natural-language", "en-us");
    snprintf(uri, sizeof uri, "ipp://%s:%s/ipp/print", pr->host, pr->port);
    return text_attr(p, TAG_URI, "printer-uri", uri);
}

static size_t print_job_header(char *out, const struct job *j, const struct printer *pr)
{
    uint32_t flags = ntohl(j->req.flags);
    char *p = ipp_start(out, OP_PRINT_JOB, j->id, pr);
    p = text_attr(p, TAG_NAME, "requesting-user-name", j->req.usernm);
    p = text_attr(p, TAG_NAME, "job-name", j->req.jobnm);
    p = text_attr(p, TAG_MIMETYPE, "document-format",
                  flags & PR_TEXT ? "text/plain" : "application/postscript");
    /* ask only for what the printer says it can do */
    int duplex = (flags & PR_DUPLEX) && pr->duplex;
    int orient = (flags & (PR_LANDSCAPE | PR_PORTRAIT)) && pr->orient;
    if (duplex || orient) {
        *p++ = TAG_JOB_ATTR;
        if (duplex)
            p = text_attr(p, TAG_KEYWORD, "sides", "two-sided-long-edge");
        if (orient)
            p = int_attr(p, TAG_ENUM, "orientation-requested",
                         flags & PR_LANDSCAPE ? ORIENT_LANDSCAPE : ORIENT_PORTRAIT);
    }
    *p++ = TAG_END_OF_ATTR;
    return (size_t)(p - out);
}

/* decode a complete chunked body in place; -1 while incomplete or invalid */
static long dechunk(char *body, size_t len)
{
    size_t in = 0, out = 0;
    for (;;) {
        char *eol = memmem(body + in, len - in, "\r\n", 2), *end;
        if (eol == NULL)
            return -1;
        unsigned long n = strtoul(body + in, &end, 16);
        if (end == body + in)
            return -1;
        in = (size_t)(eol - body) + 2;
        if (n == 0)
            return (long)out;
        if (n > len - in || len - in - n < 2)
            return -1;
        memmove(body + out, body + in, n);
        out += n;
        in += n + 2;
    }
}

/*
 * Read an HTTP response carrying IPP. Returns the IPP body length, or -1.
 * Handles "100 Continue", Content-Length, chunked and close-delimited bodies.
 */
static long read_response(int sock, char *ipp, size_t ippsize)
{
    char buf[16384], work[16384];
    size_t len = 0;
    int eof = 0;
    while (!eof) {
        ssize_t n = read(sock, buf + len, sizeof buf - 1 - len);
        if (n < 0)
            return -1;
        eof = n == 0;
        len += (size_t)n;
        buf[len] = 0;
        for (;;) {
            int code;
            char *body = strstr(buf, "\r\n\r\n");
            if (body == NULL || sscanf(buf, "HTTP/%*s %d", &code) != 1)
                break;
            body += 4;
            size_t blen = len - (size_t)(body - buf);
            if (code == 100) {      /* interim reply: discard and go on */
                memmove(buf, body, blen + 1);
                len = blen;
                continue;
            }
            if (code != 200) {
                log_msg("printer answered HTTP %d", code);
                return -1;
            }
            body[-1] = 0;           /* search the header only */
            char *cl = strcasestr(buf, "content-length:");
            int chunked = strcasestr(buf, "transfer-encoding: chunked") != NULL;
            body[-1] = '\n';
            long got = -1;
            if (chunked) {
                memcpy(work, body, blen);
                got = dechunk(work, blen);
            } else {
                size_t want = cl ? strtoul(cl + 15, NULL, 10) : blen;
                if ((cl ? blen >= want : eof) && want <= sizeof work) {
                    memcpy(work, body, want);
                    got = (long)want;
                }
            }
            if (got >= 0) {
                size_t copy = (size_t)got < ippsize ? (size_t)got : ippsize;
                memcpy(ipp, work, copy);
                return (long)copy;
            }
            break;
        }
        if (len == sizeof buf - 1)
            break;
    }
    return -1;
}

static int printer_connect(const struct printer *pr)
{
    struct addrinfo hint = { .ai_socktype = SOCK_STREAM }, *ai;
    if (getaddrinfo(pr->host, pr->port, &hint, &ai) != 0)
        return -1;
    int sock = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
    if (sock >= 0 && connect(sock, ai->ai_addr, ai->ai_addrlen) < 0) {
        close(sock);
        sock = -1;
    }
    freeaddrinfo(ai);
    if (sock >= 0) {
        struct timeval tv = { 60, 0 };
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    }
    return sock;
}

static int http_post(int sock, const struct printer *pr, const char *ipp, size_t n, long long more)
{
    char http[640];
    int h = snprintf(http, sizeof http,
                     "POST /ipp/print HTTP/1.1\r\nHost: %s:%s\r\n"
                     "Content-Type: application/ipp\r\nContent-Length: %lld\r\n"
                     "Connection: close\r\n\r\n", pr->host, pr->port, (long long)n + more);
    return writen(sock, http, h) == h && writen(sock, ipp, n) == (ssize_t)n ? 0 : -1;
}

/* does the response mention this attribute, and this text after it? */
static int has_text(const char *p, long n, const char *what)
{
    return memmem(p, (size_t)n, what, strlen(what)) != NULL;
}

/* exercise 21.3: ask each printer what it supports */
static void probe_printers(void)
{
    pthread_mutex_lock(&cfglock);
    struct printer copy[MAXPRINTER];
    int n = nprinters;
    memcpy(copy, printers, sizeof copy);
    pthread_mutex_unlock(&cfglock);
    for (int i = 0; i < n; i++) {
        char req[1024], res[8192];
        int sock = printer_connect(&copy[i]);
        if (sock < 0)
            continue;           /* unknown: keep assuming support */
        struct timeval tv = { 5, 0 };
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        char *p = ipp_start(req, OP_GET_PRINTER_ATTRS, 1, &copy[i]);
        *p++ = TAG_END_OF_ATTR;
        long got = -1;
        if (http_post(sock, &copy[i], req, (size_t)(p - req), 0) == 0)
            got = read_response(sock, res, sizeof res);
        close(sock);
        if (got < 8 || (unsigned char)res[2] != 0)
            continue;
        pthread_mutex_lock(&cfglock);
        if (i < nprinters && strcmp(printers[i].name, copy[i].name) == 0) {
            printers[i].duplex = has_text(res, got, "two-sided-long-edge");
            printers[i].orient = has_text(res, got, "orientation-requested-supported");
            log_msg("printer %s: duplex %s, orientation %s", printers[i].name,
                    printers[i].duplex ? "yes" : "no", printers[i].orient ? "yes" : "no");
        }
        pthread_mutex_unlock(&cfglock);
    }
}

static int send_job(const struct job *j)
{
    char path[PATH_MAX], hdr[2048], ipp[4096], buf[MAXLINE];
    struct printer pr;
    if (find_printer(j->req.printer, &pr) != 0) {
        log_msg("job %u: printer %s is not configured", j->id, j->req.printer);
        return -1;
    }
    struct stat st;
    job_path(path, "data", j->id);
    int fd = open(path, O_RDONLY);
    if (fd < 0 || fstat(fd, &st) < 0) {
        log_ret("job %u: data file lost", j->id);
        if (fd >= 0)
            close(fd);
        return 0;                   /* nothing to retry */
    }
    int rc = -1, sock = printer_connect(&pr);
    if (sock >= 0) {
        size_t hlen = print_job_header(hdr, j, &pr);
        int ok = http_post(sock, &pr, hdr, hlen, (long long)st.st_size) == 0;
        ssize_t r;
        while (ok && (r = read(fd, buf, sizeof buf)) > 0)
            ok = writen(sock, buf, r) == r;
        long got = ok ? read_response(sock, ipp, sizeof ipp) : -1;
        if (got < 8) {
            log_msg("job %u: no complete reply from printer", j->id);
        } else {
            uint16_t status;
            memcpy(&status, ipp + 2, 2);
            status = ntohs(status);
            if (status < 0x100)
                rc = 0;
            else                    /* exercise 21.1 */
                log_msg("job %u: printer error 0x%04x: %s", j->id, status, ipp_strerror(status));
        }
        close(sock);
    } else {
        log_msg("job %u: can't reach printer %s", j->id, pr.name);
    }
    close(fd);
    return rc;
}

/* qlock held: take j out of the queue and delete its files */
static void discard(struct job *j)
{
    struct job **pp = &head, *prev = NULL;
    while (*pp != j) {
        prev = *pp;
        pp = &prev->next;
    }
    *pp = j->next;
    if (tail == j)
        tail = prev;
    char path[PATH_MAX];
    job_path(path, "reqs", j->id);
    unlink(path);
    job_path(path, "data", j->id);
    unlink(path);
    free(j);
}

/* qlock held: the oldest job of a printer that is not waiting to retry */
static struct job *next_job(void)
{
    time_t now = time(NULL);
    for (struct job *j = head; j != NULL; j = j->next) {
        int blocked = 0;
        for (struct job *k = head; k != j; k = k->next)
            blocked |= strcmp(k->req.printer, j->req.printer) == 0;
        if (!blocked && j->not_before <= now)
            return j;
    }
    return NULL;
}

static void *printer_thread(void *arg)
{
    probe_printers();
    pthread_mutex_lock(&qlock);
    for (;;) {
        struct job *j = next_job();
        if (j == NULL) {
            struct timespec until;
            clock_gettime(CLOCK_REALTIME, &until);
            until.tv_sec += 1;
            pthread_cond_timedwait(&qwait, &qlock, &until);
            continue;
        }
        j->busy = 1;
        pthread_mutex_unlock(&qlock);
        int rc = send_job(j);
        pthread_mutex_lock(&qlock);
        j->busy = 0;
        if (rc != 0) {
            j->not_before = time(NULL) + retry_secs;
        } else {
            log_msg("job %u done", j->id);
            discard(j);
        }
    }
    return NULL;
}

/*
 * One request from printq. The kernel tells us who is asking: only root, the
 * daemon's own user or the user named in the job may cancel or move it.
 */
static void control_request(int fd, uid_t uid)
{
    char line[256], cmd[16] = "", name[32] = "", out[512];
    size_t len = 0;
    ssize_t n;
    while (len < sizeof line - 1 && (n = read(fd, line + len, sizeof line - 1 - len)) > 0)
        len += (size_t)n;
    line[len] = 0;
    unsigned id = 0;
    int args = sscanf(line, "%15s %u %31s", cmd, &id, name);
    struct passwd pwbuf, *pw = NULL;
    char space[4096];
    getpwuid_r(uid, &pwbuf, space, sizeof space, &pw);
    struct printer pr;
    const char *error = NULL;

    pthread_mutex_lock(&qlock);
    if (args == 1 && strcmp(cmd, "status") == 0) {
        for (struct job *j = head; j != NULL; j = j->next) {
            int k = snprintf(out, sizeof out, "%u %s %s %u bytes %s %s\n", j->id, j->req.usernm,
                             j->req.printer, ntohl(j->req.size),
                             j->busy ? "printing" : j->not_before ? "retrying" : "waiting",
                             j->req.jobnm);
            send(fd, out, (size_t)k < sizeof out ? (size_t)k : sizeof out - 1,
                 MSG_NOSIGNAL | MSG_DONTWAIT);
        }
    } else if ((args == 2 && strcmp(cmd, "cancel") == 0) ||
               (args == 3 && strcmp(cmd, "move") == 0)) {
        struct job *j = head;
        while (j != NULL && j->id != id)
            j = j->next;
        if (j == NULL)
            error = "no such job";
        else if (uid != 0 && uid != geteuid() && (pw == NULL || strcmp(pw->pw_name, j->req.usernm) != 0))
            error = "permission denied";
        else if (j->busy)
            error = "job is being printed";
        else if (cmd[0] == 'c')
            discard(j);
        else if (find_printer(name, &pr) != 0)
            error = "no such printer";
        else {
            char path[PATH_MAX];
            memcpy(j->req.printer, pr.name, sizeof pr.name);
            j->not_before = 0;
            job_path(path, "reqs", j->id);
            int f = open(path, O_WRONLY);
            if (f < 0 || writen(f, &j->req, sizeof j->req) != sizeof j->req)
                log_ret("job %u: can't record the move", j->id);
            if (f >= 0)
                close(f);
            pthread_cond_signal(&qwait);
        }
        if (error == NULL)
            send(fd, "ok\n", 3, MSG_NOSIGNAL);
    } else {
        error = "bad request";
    }
    pthread_mutex_unlock(&qlock);
    if (error != NULL) {
        int k = snprintf(out, sizeof out, "error: %s\n", error);
        send(fd, out, (size_t)k, MSG_NOSIGNAL);
    }
}

static void *control_thread(void *arg)
{
    int lfd = (int)(intptr_t)arg;
    for (;;) {
        uid_t uid;
        int fd = serv_accept(lfd, &uid);
        if (fd < 0)
            continue;
        struct timeval tv = { 5, 0 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        control_request(fd, uid);
        close(fd);
    }
    return NULL;
}

/* all signals are blocked everywhere and collected here */
static void *signal_thread(void *arg)
{
    sigset_t *set = arg;
    for (;;) {
        int signo;
        if (sigwait(set, &signo) != 0)
            continue;
        if (signo == SIGHUP) {
            read_config(0);
            log_msg("configuration reread");
        } else if (signo == SIGTERM || signo == SIGINT) {
            log_msg("terminating");
            exit(0);
        }
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    int c, debug = 0;
    while ((c = getopt(argc, argv, "dc:")) != -1)
        switch (c) {
        case 'd': debug = 1; break;
        case 'c': config = optarg; break;
        default:  err_quit("usage: printd [-d] [-c configfile]");
        }
    log_to_stderr = debug;
    static char abs_config[PATH_MAX];
    if (realpath(config, abs_config) == NULL)
        err_sys("can't find %s", config);
    config = abs_config;            /* daemonize() changes directory */
    if (!debug)
        daemonize("printd");
    log_open("printd", LOG_PID, LOG_LPR);
    read_config(1);

    char path[PATH_MAX];
    const char *subs[] = { "", "/data", "/reqs" };
    for (int i = 0; i < 3; i++) {
        snprintf(path, sizeof path, "%s%s", spool, subs[i]);
        /* others may reach the control socket, not list or read the spool */
        if (mkdir(path, i ? 0700 : 0711) < 0 && errno != EEXIST)
            log_sys("can't create %s", path);
    }
    snprintf(path, sizeof path, "%s/lock", spool);
    int lk = open(path, O_RDWR | O_CREAT, 0600);
    if (lk < 0 || lockfile(lk) < 0)
        log_quit("printd already running on %s", spool);

    static sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGHUP);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGINT);
    signal_restart(SIGPIPE, SIG_IGN);
    pthread_sigmask(SIG_BLOCK, &set, NULL);
    recover();

    snprintf(path, sizeof path, "%s/control", spool);
    int cfd = serv_listen(path);
    if (cfd < 0 || chmod(path, 0666) < 0)
        log_sys("can't create %s", path);

    pthread_t tid;
    int e;
    if ((e = pthread_create(&tid, NULL, control_thread, (void *)(intptr_t)cfd)) != 0 ||
        (e = pthread_create(&tid, NULL, signal_thread, &set)) != 0 ||
        (e = pthread_create(&tid, NULL, printer_thread, NULL)) != 0)
        log_exit(e, "can't create thread");

    /* The request protocol has no authentication: listen on loopback only. */
    struct sockaddr_in addr = { .sin_family = AF_INET, .sin_port = htons(atoi(listen_port)),
                                .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
    int lfd = initserver(SOCK_STREAM, (struct sockaddr *)&addr, sizeof addr, 10);
    if (lfd < 0)
        log_sys("can't listen on port %s", listen_port);
    for (;;) {
        int sock = accept(lfd, NULL, NULL);
        if (sock < 0) {
            if (errno != EINTR && errno != ECONNABORTED)
                log_sys("accept failed");
            continue;
        }
        set_cloexec(sock);
        if ((e = pthread_create(&tid, NULL, client_thread, (void *)(intptr_t)sock)) != 0) {
            log_msg("can't create thread: %s", strerror(e));
            close(sock);
        }
    }
}
