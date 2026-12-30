/* <trace.h>: tracing of the calling process. Each stream keeps its events in a queue bounded by
 * streamsize; a stream with a log writes them to the file on flush, shutdown, or when full
 * (POSIX_TRACE_FLUSH). The logsize limit and inheritance across fork are not applied. */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/trace.h"
typedef struct Event { struct Event *next; struct posix_trace_event_info info; size_t len; unsigned char data[]; } Event;
typedef struct {
    int used, running, log_fd, prerecorded, overrun, flush_error, full;
    trace_attr_t attr;
    trace_event_set_t filter;
    Event *head, *tail;
    size_t bytes;
    unsigned next_type;
    /* a log opened for reading */
    Event *cursor;
    char (*names)[TRACE_EVENT_NAME_MAX];
    unsigned nnames;
} Stream;
static Stream streams[TRACE_SYS_MAX + 1];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t arrived = PTHREAD_COND_INITIALIZER;
static char user_names[TRACE_USER_EVENT_MAX][TRACE_EVENT_NAME_MAX];
static unsigned nuser;
#define FIRST_USER (POSIX_TRACE_UNNAMED_USEREVENT + 1)
static const char *const system_names[] = {"", "posix_trace_start", "posix_trace_stop", "posix_trace_overflow", "posix_trace_resume",
    "posix_trace_flush_start", "posix_trace_flush_stop", "posix_trace_error", "posix_trace_filter", "posix_trace_unnamed_userevent"};

/* ---- attributes ---- */
int posix_trace_attr_init(trace_attr_t *a) {
    memset(a, 0, sizeof *a);
    strcpy(a->genversion, "FUNCTION-POSIX-17 1.0");
    clock_getres(CLOCK_REALTIME, &a->clockres);
    a->inherit = POSIX_TRACE_CLOSE_FOR_CHILD;
    a->streamfull = POSIX_TRACE_LOOP;
    a->logfull = POSIX_TRACE_LOOP;
    a->streamsize = 65536; a->logsize = 1 << 20; a->maxdatasize = 1024;
    return 0;
}
int posix_trace_attr_destroy(trace_attr_t *a) { memset(a, 0, sizeof *a); return 0; }
int posix_trace_attr_getclockres(const trace_attr_t *a, struct timespec *r) { *r = a->clockres; return 0; }
int posix_trace_attr_getcreatetime(const trace_attr_t *a, struct timespec *r) { *r = a->createtime; return 0; }
int posix_trace_attr_getgenversion(const trace_attr_t *a, char *s) { strcpy(s, a->genversion); return 0; }
int posix_trace_attr_getname(const trace_attr_t *a, char *s) { strcpy(s, a->name); return 0; }
int posix_trace_attr_setname(trace_attr_t *a, const char *s) { size_t n = strnlen(s, TRACE_NAME_MAX - 1); memcpy(a->name, s, n); a->name[n] = 0; return 0; }
#define ATTR(name, field, type, ok) \
    int posix_trace_attr_get##name(const trace_attr_t *a, type *v) { *v = a->field; return 0; } \
    int posix_trace_attr_set##name(trace_attr_t *a, type v) { if (!(ok)) return EINVAL; a->field = v; return 0; }
ATTR(inherited, inherit, int, v == POSIX_TRACE_CLOSE_FOR_CHILD || v == POSIX_TRACE_INHERITED)
ATTR(logfullpolicy, logfull, int, v == POSIX_TRACE_LOOP || v == POSIX_TRACE_UNTIL_FULL || v == POSIX_TRACE_APPEND)
ATTR(streamfullpolicy, streamfull, int, v == POSIX_TRACE_LOOP || v == POSIX_TRACE_UNTIL_FULL || v == POSIX_TRACE_FLUSH)
ATTR(logsize, logsize, size_t, 1)
ATTR(streamsize, streamsize, size_t, 1)
ATTR(maxdatasize, maxdatasize, size_t, v <= 1 << 20)
int posix_trace_attr_getmaxusereventsize(const trace_attr_t *a, size_t len, size_t *size) {
    *size = sizeof(Event) + (len < a->maxdatasize ? len : a->maxdatasize);
    return 0;
}
int posix_trace_attr_getmaxsystemeventsize(const trace_attr_t *a, size_t *size) { (void)a; *size = sizeof(Event) + sizeof(trace_event_set_t) * 2; return 0; }

/* ---- event sets ---- */
int posix_trace_eventset_empty(trace_event_set_t *s) { memset(s, 0, sizeof *s); return 0; }
int posix_trace_eventset_add(trace_event_id_t e, trace_event_set_t *s) { if (e >= 256) return EINVAL; s->bits[e / 64] |= 1ULL << (e % 64); return 0; }
int posix_trace_eventset_del(trace_event_id_t e, trace_event_set_t *s) { if (e >= 256) return EINVAL; s->bits[e / 64] &= ~(1ULL << (e % 64)); return 0; }
int posix_trace_eventset_ismember(trace_event_id_t e, const trace_event_set_t *s, int *yes) { if (e >= 256) return EINVAL; *yes = (int)(s->bits[e / 64] >> (e % 64) & 1); return 0; }
int posix_trace_eventset_fill(trace_event_set_t *s, int what) {
    if (what == POSIX_TRACE_ALL_EVENTS) { memset(s, 0xff, sizeof *s); return 0; }
    if (what != POSIX_TRACE_WOPID_EVENTS && what != POSIX_TRACE_SYSTEM_EVENTS) return EINVAL;
    memset(s, 0, sizeof *s);
    for (unsigned e = POSIX_TRACE_START; e < POSIX_TRACE_UNNAMED_USEREVENT; e++) posix_trace_eventset_add(e, s);
    return 0;
}

/* ---- streams ---- */
static Stream *get(trace_id_t id) { return id >= 1 && id <= TRACE_SYS_MAX && streams[id].used ? &streams[id] : NULL; }
static void drop_events(Stream *s) {
    for (Event *e = s->head, *n; e; e = n) { n = e->next; free(e); }
    s->head = s->tail = s->cursor = NULL;
    s->bytes = 0;
}
static int write_all(int fd, const void *p, size_t n) {
    while (n) {
        ssize_t w = write(fd, p, n);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) return -1;
        p = (const char *)p + w; n -= (size_t)w;
    }
    return 0;
}
/* log records: 'N' id name, or 'E' info length data */
static int flush_locked(Stream *s) {
    if (s->log_fd < 0) return EINVAL;
    for (unsigned i = 0; i < nuser; i++) {
        char rec[1 + sizeof i + TRACE_EVENT_NAME_MAX] = {'N'};
        unsigned id = FIRST_USER + i;
        memcpy(rec + 1, &id, sizeof id); memcpy(rec + 1 + sizeof id, user_names[i], TRACE_EVENT_NAME_MAX);
        if (write_all(s->log_fd, rec, sizeof rec)) return s->flush_error = errno;
    }
    for (Event *e = s->head; e; e = e->next) {
        if (write_all(s->log_fd, "E", 1) || write_all(s->log_fd, &e->info, sizeof e->info) || write_all(s->log_fd, &e->len, sizeof e->len) || write_all(s->log_fd, e->data, e->len)) return s->flush_error = errno;
    }
    drop_events(s);
    s->full = 0;
    return 0;
}
static void record(Stream *s, trace_event_id_t type, const void *data, size_t len, void *address) {
    int filtered = 0;
    posix_trace_eventset_ismember(type, &s->filter, &filtered);
    if (filtered) return;
    size_t keep = len < s->attr.maxdatasize || type < FIRST_USER ? len : s->attr.maxdatasize, size = sizeof(Event) + keep;
    if (s->bytes + size > s->attr.streamsize) {
        if (s->attr.streamfull == POSIX_TRACE_FLUSH && s->log_fd >= 0) flush_locked(s);
        else if (s->attr.streamfull == POSIX_TRACE_UNTIL_FULL) { s->full = 1; s->overrun = 1; return; }
        while (s->bytes + size > s->attr.streamsize && s->head) {
            Event *old = s->head;
            s->head = old->next;
            if (!s->head) s->tail = NULL;
            s->bytes -= sizeof(Event) + old->len;
            free(old);
            s->overrun = 1;
        }
        if (s->bytes + size > s->attr.streamsize) { s->overrun = 1; return; }
    }
    Event *e = malloc(size);
    if (!e) { s->overrun = 1; return; }
    memset(&e->info, 0, sizeof e->info);
    e->next = NULL;
    e->info.posix_event_id = type;
    e->info.posix_pid = getpid();
    e->info.posix_prog_address = address;
    e->info.posix_thread_id = pthread_self();
    clock_gettime(CLOCK_REALTIME, &e->info.posix_timestamp);
    e->info.posix_truncation_status = keep < len ? POSIX_TRACE_TRUNCATED_RECORD : POSIX_TRACE_NOT_TRUNCATED;
    e->len = keep;
    if (keep) memcpy(e->data, data, keep);
    if (s->tail) s->tail->next = e; else s->head = e;
    s->tail = e;
    s->bytes += size;
    pthread_cond_broadcast(&arrived);
}
static int create(pid_t pid, const trace_attr_t *a, int log_fd, trace_id_t *id) {
    if (pid && pid != getpid()) return EPERM;          /* only this process can be traced */
    pthread_mutex_lock(&lock);
    unsigned i = 1;
    while (i <= TRACE_SYS_MAX && streams[i].used) i++;
    if (i > TRACE_SYS_MAX) { pthread_mutex_unlock(&lock); return EAGAIN; }
    Stream *s = &streams[i];
    memset(s, 0, sizeof *s);
    s->used = 1;
    s->log_fd = log_fd;
    s->next_type = 1;
    if (a) s->attr = *a; else posix_trace_attr_init(&s->attr);
    if (!a && log_fd >= 0) s->attr.streamfull = POSIX_TRACE_FLUSH;
    clock_gettime(CLOCK_REALTIME, &s->attr.createtime);
    pthread_mutex_unlock(&lock);
    *id = i;
    return 0;
}
int posix_trace_create(pid_t pid, const trace_attr_t *restrict a, trace_id_t *restrict id) {
    if (a && a->streamfull == POSIX_TRACE_FLUSH) return EINVAL;
    return create(pid, a, -1, id);
}
int posix_trace_create_withlog(pid_t pid, const trace_attr_t *restrict a, int fd, trace_id_t *restrict id) {
    int flags = fcntl(fd, F_GETFL);
    if (flags < 0 || (flags & O_ACCMODE) == O_RDONLY) return EBADF;
    if (write_all(fd, "P17TRC1", 8)) return errno;
    int rc = create(pid, a, fd, id);
    if (!rc && write_all(fd, &streams[*id].attr, sizeof(trace_attr_t))) return errno;
    return rc;
}
int posix_trace_start(trace_id_t id) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    if (s && !s->running && !s->prerecorded) { s->running = 1; record(s, POSIX_TRACE_START, &s->filter, sizeof s->filter, NULL); }
    int rc = s && !s->prerecorded ? 0 : EINVAL;
    pthread_mutex_unlock(&lock);
    return rc;
}
int posix_trace_stop(trace_id_t id) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    if (s && s->running) { record(s, POSIX_TRACE_STOP, NULL, 0, NULL); s->running = 0; pthread_cond_broadcast(&arrived); }
    int rc = s && !s->prerecorded ? 0 : EINVAL;
    pthread_mutex_unlock(&lock);
    return rc;
}
int posix_trace_clear(trace_id_t id) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    if (s && !s->prerecorded) { drop_events(s); s->overrun = s->full = 0; }
    int rc = s && !s->prerecorded ? 0 : EINVAL;
    pthread_mutex_unlock(&lock);
    return rc;
}
int posix_trace_flush(trace_id_t id) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    int rc = s && !s->prerecorded ? flush_locked(s) : EINVAL;
    pthread_mutex_unlock(&lock);
    return rc;
}
static void destroy(Stream *s) {
    drop_events(s);
    free(s->names);
    s->used = 0;
    pthread_cond_broadcast(&arrived);
}
int posix_trace_shutdown(trace_id_t id) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    int rc = s && !s->prerecorded ? 0 : EINVAL;
    if (!rc) {
        if (s->log_fd >= 0) { if (s->running) record(s, POSIX_TRACE_STOP, NULL, 0, NULL); rc = flush_locked(s); }
        destroy(s);
    }
    pthread_mutex_unlock(&lock);
    return rc;
}
void posix_trace_event(trace_event_id_t type, const void *restrict data, size_t len) {
    if (type < FIRST_USER - 1 || type >= 256) return;
    pthread_mutex_lock(&lock);
    for (int i = 1; i <= TRACE_SYS_MAX; i++)
        if (streams[i].used && streams[i].running) record(&streams[i], type, data, len, __builtin_return_address(0));
    pthread_mutex_unlock(&lock);
}
int posix_trace_get_attr(trace_id_t id, trace_attr_t *a) {
    Stream *s = get(id);
    if (!s) return EINVAL;
    *a = s->attr;
    return 0;
}
int posix_trace_get_status(trace_id_t id, struct posix_trace_status_info *st) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    if (s) {
        memset(st, 0, sizeof *st);
        st->posix_stream_status = s->running ? POSIX_TRACE_RUNNING : POSIX_TRACE_SUSPENDED;
        st->posix_stream_full_status = s->full ? POSIX_TRACE_FULL : POSIX_TRACE_NOT_FULL;
        st->posix_stream_overrun_status = s->overrun ? POSIX_TRACE_OVERRUN : POSIX_TRACE_NO_OVERRUN;
        st->posix_stream_flush_error = s->flush_error;
        s->overrun = 0;
    }
    pthread_mutex_unlock(&lock);
    return s ? 0 : EINVAL;
}
int posix_trace_get_filter(trace_id_t id, trace_event_set_t *set) {
    Stream *s = get(id);
    if (!s || s->prerecorded) return EINVAL;
    *set = s->filter;
    return 0;
}
int posix_trace_set_filter(trace_id_t id, const trace_event_set_t *set, int how) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    int rc = s && !s->prerecorded ? 0 : EINVAL;
    if (!rc) {
        trace_event_set_t change[2] = {s->filter, s->filter};
        for (int i = 0; i < 4; i++) {
            if (how == POSIX_TRACE_SET_EVENTSET) change[1].bits[i] = set->bits[i];
            else if (how == POSIX_TRACE_ADD_EVENTSET) change[1].bits[i] |= set->bits[i];
            else if (how == POSIX_TRACE_SUB_EVENTSET) change[1].bits[i] &= ~set->bits[i];
            else rc = EINVAL;
        }
        if (!rc) { s->filter = change[1]; if (s->running) record(s, POSIX_TRACE_FILTER, change, sizeof change, NULL); }
    }
    pthread_mutex_unlock(&lock);
    return rc;
}

/* ---- event types ---- */
int posix_trace_eventid_open(const char *restrict name, trace_event_id_t *restrict id) {
    if (strlen(name) >= TRACE_EVENT_NAME_MAX) return ENAMETOOLONG;
    pthread_mutex_lock(&lock);
    unsigned i = 0;
    while (i < nuser && strcmp(user_names[i], name)) i++;
    if (i == nuser && nuser < TRACE_USER_EVENT_MAX) strcpy(user_names[nuser++], name);
    *id = i < nuser ? FIRST_USER + i : POSIX_TRACE_UNNAMED_USEREVENT;
    pthread_mutex_unlock(&lock);
    return 0;
}
int posix_trace_trid_eventid_open(trace_id_t id, const char *restrict name, trace_event_id_t *restrict event) {
    Stream *s = get(id);
    if (!s || s->prerecorded) return EINVAL;
    return posix_trace_eventid_open(name, event);
}
int posix_trace_eventid_equal(trace_id_t id, trace_event_id_t a, trace_event_id_t b) { (void)id; return a == b; }
static const char *type_name(const Stream *s, trace_event_id_t e) {
    if (e >= POSIX_TRACE_START && e < FIRST_USER) return system_names[e];
    if (s->prerecorded) return e >= FIRST_USER && e - FIRST_USER < s->nnames && s->names[e - FIRST_USER][0] ? s->names[e - FIRST_USER] : NULL;
    return e >= FIRST_USER && e - FIRST_USER < nuser ? user_names[e - FIRST_USER] : NULL;
}
int posix_trace_eventid_get_name(trace_id_t id, trace_event_id_t e, char *name) {
    Stream *s = get(id);
    const char *n = s ? type_name(s, e) : NULL;
    if (!n) return EINVAL;
    strcpy(name, n);
    return 0;
}
int posix_trace_eventtypelist_getnext_id(trace_id_t id, trace_event_id_t *restrict e, int *restrict unavailable) {
    Stream *s = get(id);
    if (!s) return EINVAL;
    unsigned total = FIRST_USER + (s->prerecorded ? s->nnames : nuser);
    *unavailable = s->next_type >= total;
    if (!*unavailable) *e = s->next_type++;
    return 0;
}
int posix_trace_eventtypelist_rewind(trace_id_t id) {
    Stream *s = get(id);
    if (!s) return EINVAL;
    s->next_type = 1;
    return 0;
}

/* ---- reading ---- */
static void deliver(const Event *e, struct posix_trace_event_info *info, void *data, size_t num, size_t *len) {
    *info = e->info;
    size_t n = e->len < num ? e->len : num;
    if (n < e->len) info->posix_truncation_status = POSIX_TRACE_TRUNCATED_READ;
    if (n) memcpy(data, e->data, n);
    *len = n;
}
static int next_event(trace_id_t id, struct posix_trace_event_info *info, void *data, size_t num, size_t *len, int *unavailable, int wait, const struct timespec *until) {
    pthread_mutex_lock(&lock);
    int rc = 0;
    for (;;) {
        Stream *s = get(id);
        if (!s || (!s->prerecorded && s->log_fd >= 0) || (s->prerecorded && wait != 1)) { rc = EINVAL; break; }
        if (s->prerecorded) {
            *unavailable = !s->cursor;
            if (s->cursor) { deliver(s->cursor, info, data, num, len); s->cursor = s->cursor->next; }
            break;
        }
        if (s->head) {
            Event *e = s->head;
            deliver(e, info, data, num, len);
            s->head = e->next;
            if (!s->head) s->tail = NULL;
            s->bytes -= sizeof(Event) + e->len;
            free(e);
            s->full = 0;
            *unavailable = 0;
            break;
        }
        *unavailable = 1;
        if (!wait) break;
        if (wait == 2) {
            if (until->tv_nsec < 0 || until->tv_nsec >= 1000000000) { rc = EINVAL; break; }
            if (pthread_cond_timedwait(&arrived, &lock, until) == ETIMEDOUT) { rc = ETIMEDOUT; break; }
        } else pthread_cond_wait(&arrived, &lock);
    }
    pthread_mutex_unlock(&lock);
    return rc;
}
int posix_trace_getnext_event(trace_id_t id, struct posix_trace_event_info *restrict info, void *restrict data, size_t num, size_t *restrict len, int *restrict unavailable) {
    return next_event(id, info, data, num, len, unavailable, 1, NULL);
}
int posix_trace_trygetnext_event(trace_id_t id, struct posix_trace_event_info *restrict info, void *restrict data, size_t num, size_t *restrict len, int *restrict unavailable) {
    return next_event(id, info, data, num, len, unavailable, 0, NULL);
}
int posix_trace_timedgetnext_event(trace_id_t id, struct posix_trace_event_info *restrict info, void *restrict data, size_t num, size_t *restrict len,
                                   int *restrict unavailable, const struct timespec *restrict until) {
    return next_event(id, info, data, num, len, unavailable, 2, until);
}

/* ---- logs ---- */
static int read_all(int fd, void *p, size_t n) {
    while (n) {
        ssize_t r = read(fd, p, n);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return -1;
        p = (char *)p + r; n -= (size_t)r;
    }
    return 0;
}
int posix_trace_open(int fd, trace_id_t *id) {
    char magic[8];
    trace_attr_t a;
    if (lseek(fd, 0, SEEK_SET) < 0 || read_all(fd, magic, 8) || memcmp(magic, "P17TRC1", 8) || read_all(fd, &a, sizeof a)) return EINVAL;
    int rc = create(0, &a, -1, id);
    if (rc) return rc;
    pthread_mutex_lock(&lock);
    Stream *s = get(*id);
    s->attr = a;
    s->prerecorded = 1;
    s->names = calloc(TRACE_USER_EVENT_MAX, sizeof *s->names);
    char tag;
    while (s->names && !read_all(fd, &tag, 1)) {
        if (tag == 'N') {
            unsigned e;
            char name[TRACE_EVENT_NAME_MAX];
            if (read_all(fd, &e, sizeof e) || read_all(fd, name, sizeof name) || e < FIRST_USER || e - FIRST_USER >= TRACE_USER_EVENT_MAX) break;
            memcpy(s->names[e - FIRST_USER], name, sizeof name);
            s->names[e - FIRST_USER][TRACE_EVENT_NAME_MAX - 1] = 0;
            if (e - FIRST_USER >= s->nnames) s->nnames = e - FIRST_USER + 1;
        } else {
            struct posix_trace_event_info info;
            size_t n;
            if (tag != 'E' || read_all(fd, &info, sizeof info) || read_all(fd, &n, sizeof n) || n > 1 << 20) break;
            Event *e = malloc(sizeof *e + n);
            if (!e || read_all(fd, e->data, n)) { free(e); break; }
            e->next = NULL; e->info = info; e->len = n;
            if (s->tail) s->tail->next = e; else s->head = e;
            s->tail = e;
        }
    }
    s->cursor = s->head;
    pthread_mutex_unlock(&lock);
    return 0;
}
int posix_trace_rewind(trace_id_t id) {
    Stream *s = get(id);
    if (!s || !s->prerecorded) return EINVAL;
    s->cursor = s->head;
    return 0;
}
int posix_trace_close(trace_id_t id) {
    pthread_mutex_lock(&lock);
    Stream *s = get(id);
    int rc = s && s->prerecorded ? 0 : EINVAL;
    if (!rc) destroy(s);
    pthread_mutex_unlock(&lock);
    return rc;
}
