/* <trace.h>: the host does not ship one. Only the calling process can be traced. */
#ifndef P17_TRACE_H
#define P17_TRACE_H
#include <pthread.h>
#include <sys/types.h>
#include <time.h>
#define TRACE_EVENT_NAME_MAX 64
#define TRACE_NAME_MAX 64
#define TRACE_USER_EVENT_MAX 128
#define TRACE_SYS_MAX 8
typedef unsigned trace_id_t;
typedef unsigned trace_event_id_t;
typedef struct { unsigned long long bits[4]; } trace_event_set_t;
typedef struct {
    char genversion[TRACE_NAME_MAX], name[TRACE_NAME_MAX];
    struct timespec createtime, clockres;
    int inherit, streamfull, logfull;
    size_t streamsize, logsize, maxdatasize;
} trace_attr_t;
struct posix_trace_event_info {
    trace_event_id_t posix_event_id;
    pid_t posix_pid;
    void *posix_prog_address;
    pthread_t posix_thread_id;
    struct timespec posix_timestamp;
    int posix_truncation_status;
};
struct posix_trace_status_info {
    int posix_stream_status, posix_stream_full_status, posix_stream_overrun_status;
    int posix_stream_flush_status, posix_stream_flush_error, posix_log_overrun_status, posix_log_full_status;
};
enum { POSIX_TRACE_RUNNING = 1, POSIX_TRACE_SUSPENDED };
enum { POSIX_TRACE_NOT_FULL = 0, POSIX_TRACE_FULL };
enum { POSIX_TRACE_NO_OVERRUN = 0, POSIX_TRACE_OVERRUN };
enum { POSIX_TRACE_NOT_FLUSHING = 0, POSIX_TRACE_FLUSHING };
enum { POSIX_TRACE_NOT_TRUNCATED = 0, POSIX_TRACE_TRUNCATED_RECORD, POSIX_TRACE_TRUNCATED_READ };
enum { POSIX_TRACE_LOOP = 1, POSIX_TRACE_UNTIL_FULL, POSIX_TRACE_FLUSH, POSIX_TRACE_APPEND };
enum { POSIX_TRACE_CLOSE_FOR_CHILD = 0, POSIX_TRACE_INHERITED };
enum { POSIX_TRACE_WOPID_EVENTS = 1, POSIX_TRACE_SYSTEM_EVENTS, POSIX_TRACE_ALL_EVENTS };
enum { POSIX_TRACE_SET_EVENTSET = 1, POSIX_TRACE_ADD_EVENTSET, POSIX_TRACE_SUB_EVENTSET };
/* system events occupy the first identifiers */
enum { POSIX_TRACE_START = 1, POSIX_TRACE_STOP, POSIX_TRACE_OVERFLOW, POSIX_TRACE_RESUME, POSIX_TRACE_FLUSH_START,
       POSIX_TRACE_FLUSH_STOP, POSIX_TRACE_ERROR, POSIX_TRACE_FILTER, POSIX_TRACE_UNNAMED_USEREVENT };

int posix_trace_attr_destroy(trace_attr_t *);
int posix_trace_attr_getclockres(const trace_attr_t *, struct timespec *);
int posix_trace_attr_getcreatetime(const trace_attr_t *, struct timespec *);
int posix_trace_attr_getgenversion(const trace_attr_t *, char *);
int posix_trace_attr_getinherited(const trace_attr_t *, int *);
int posix_trace_attr_getlogfullpolicy(const trace_attr_t *, int *);
int posix_trace_attr_getlogsize(const trace_attr_t *, size_t *);
int posix_trace_attr_getmaxdatasize(const trace_attr_t *, size_t *);
int posix_trace_attr_getmaxsystemeventsize(const trace_attr_t *, size_t *);
int posix_trace_attr_getmaxusereventsize(const trace_attr_t *, size_t, size_t *);
int posix_trace_attr_getname(const trace_attr_t *, char *);
int posix_trace_attr_getstreamfullpolicy(const trace_attr_t *, int *);
int posix_trace_attr_getstreamsize(const trace_attr_t *, size_t *);
int posix_trace_attr_init(trace_attr_t *);
int posix_trace_attr_setinherited(trace_attr_t *, int);
int posix_trace_attr_setlogfullpolicy(trace_attr_t *, int);
int posix_trace_attr_setlogsize(trace_attr_t *, size_t);
int posix_trace_attr_setmaxdatasize(trace_attr_t *, size_t);
int posix_trace_attr_setname(trace_attr_t *, const char *);
int posix_trace_attr_setstreamfullpolicy(trace_attr_t *, int);
int posix_trace_attr_setstreamsize(trace_attr_t *, size_t);
int posix_trace_clear(trace_id_t);
int posix_trace_close(trace_id_t);
int posix_trace_create(pid_t, const trace_attr_t *, trace_id_t *);
int posix_trace_create_withlog(pid_t, const trace_attr_t *, int, trace_id_t *);
void posix_trace_event(trace_event_id_t, const void *, size_t);
int posix_trace_eventid_equal(trace_id_t, trace_event_id_t, trace_event_id_t);
int posix_trace_eventid_get_name(trace_id_t, trace_event_id_t, char *);
int posix_trace_eventid_open(const char *, trace_event_id_t *);
int posix_trace_eventset_add(trace_event_id_t, trace_event_set_t *);
int posix_trace_eventset_del(trace_event_id_t, trace_event_set_t *);
int posix_trace_eventset_empty(trace_event_set_t *);
int posix_trace_eventset_fill(trace_event_set_t *, int);
int posix_trace_eventset_ismember(trace_event_id_t, const trace_event_set_t *, int *);
int posix_trace_eventtypelist_getnext_id(trace_id_t, trace_event_id_t *, int *);
int posix_trace_eventtypelist_rewind(trace_id_t);
int posix_trace_flush(trace_id_t);
int posix_trace_get_attr(trace_id_t, trace_attr_t *);
int posix_trace_get_filter(trace_id_t, trace_event_set_t *);
int posix_trace_get_status(trace_id_t, struct posix_trace_status_info *);
int posix_trace_getnext_event(trace_id_t, struct posix_trace_event_info *, void *, size_t, size_t *, int *);
int posix_trace_open(int, trace_id_t *);
int posix_trace_rewind(trace_id_t);
int posix_trace_set_filter(trace_id_t, const trace_event_set_t *, int);
int posix_trace_shutdown(trace_id_t);
int posix_trace_start(trace_id_t);
int posix_trace_stop(trace_id_t);
int posix_trace_timedgetnext_event(trace_id_t, struct posix_trace_event_info *, void *, size_t, size_t *, int *, const struct timespec *);
int posix_trace_trid_eventid_open(trace_id_t, const char *, trace_event_id_t *);
int posix_trace_trygetnext_event(trace_id_t, struct posix_trace_event_info *, void *, size_t, size_t *, int *);
#endif
