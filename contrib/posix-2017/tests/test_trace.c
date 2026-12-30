/* no host implementation exists: check the behaviour the specification describes */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include "p17.h"
#include "../include/trace.h"
#define F(f) __typeof__(f) p17_##f;
F(posix_trace_attr_init) F(posix_trace_attr_setname) F(posix_trace_attr_getname) F(posix_trace_attr_setstreamsize) F(posix_trace_attr_setmaxdatasize)
F(posix_trace_attr_setstreamfullpolicy) F(posix_trace_attr_setinherited) F(posix_trace_create) F(posix_trace_create_withlog) F(posix_trace_start) F(posix_trace_stop)
F(posix_trace_shutdown) F(posix_trace_eventid_open) F(posix_trace_eventid_get_name) F(posix_trace_getnext_event) F(posix_trace_trygetnext_event)
F(posix_trace_timedgetnext_event) F(posix_trace_eventset_empty) F(posix_trace_eventset_add) F(posix_trace_eventset_ismember) F(posix_trace_eventset_fill) F(posix_trace_set_filter)
F(posix_trace_get_status) F(posix_trace_open) F(posix_trace_rewind) F(posix_trace_close) F(posix_trace_eventtypelist_getnext_id) F(posix_trace_eventtypelist_rewind)
F(posix_trace_clear) F(posix_trace_flush)
extern void p17_posix_trace_event(trace_event_id_t, const void *, size_t);
static struct posix_trace_event_info info;
static char data[256], name[TRACE_EVENT_NAME_MAX];
static size_t len;
static int none;
static int take(trace_id_t id) { memset(data, 0, sizeof data); return p17_posix_trace_trygetnext_event(id, &info, data, sizeof data, &len, &none) || none ? -1 : (int)info.posix_event_id; }

int main(void) {
    trace_attr_t a;
    trace_id_t t, log;
    trace_event_id_t e1, e2, again;
    p17_posix_trace_attr_init(&a);
    p17_posix_trace_attr_setname(&a, "test stream");
    CHECK(!p17_posix_trace_attr_getname(&a, name) && !strcmp(name, "test stream"), "name");
    CHECK(p17_posix_trace_attr_setinherited(&a, 77) == EINVAL, "inherited");
    CHECK(!p17_posix_trace_create(0, &a, &t) && p17_posix_trace_create(1, &a, &log) == EPERM, "create");
    CHECK(!p17_posix_trace_eventid_open("alpha", &e1) && !p17_posix_trace_eventid_open("beta", &e2) && !p17_posix_trace_eventid_open("alpha", &again) && e1 == again && e1 != e2, "event ids");
    CHECK(!p17_posix_trace_eventid_get_name(t, e2, name) && !strcmp(name, "beta"), "event name");
    p17_posix_trace_event(e1, "before start", 12);
    CHECK(take(t) == -1, "nothing before start");
    p17_posix_trace_start(t);
    p17_posix_trace_event(e1, "one", 4);
    p17_posix_trace_event(e2, "two", 4);
    CHECK(take(t) == POSIX_TRACE_START, "start event");
    CHECK(take(t) == (int)e1 && !strcmp(data, "one") && len == 4 && info.posix_pid == getpid(), "first event");
    CHECK(p17_posix_trace_trygetnext_event(t, &info, data, 2, &len, &none) == 0 && len == 2 && info.posix_truncation_status == POSIX_TRACE_TRUNCATED_READ, "truncated read");
    trace_event_set_t set;
    int yes;
    p17_posix_trace_eventset_empty(&set); p17_posix_trace_eventset_add(e1, &set);
    CHECK(!p17_posix_trace_eventset_ismember(e1, &set, &yes) && yes && !p17_posix_trace_eventset_ismember(e2, &set, &yes) && !yes, "event set");
    CHECK(!p17_posix_trace_set_filter(t, &set, POSIX_TRACE_SET_EVENTSET), "set filter");
    p17_posix_trace_event(e1, "filtered", 9);
    p17_posix_trace_event(e2, "kept", 5);
    CHECK(take(t) == POSIX_TRACE_FILTER && take(t) == (int)e2 && !strcmp(data, "kept") && take(t) == -1, "filtering");
    struct timespec until;
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_nsec += 20000000; if (until.tv_nsec >= 1000000000) until.tv_nsec -= 1000000000, until.tv_sec++;
    CHECK(p17_posix_trace_timedgetnext_event(t, &info, data, sizeof data, &len, &none, &until) == ETIMEDOUT, "timed read");
    int types = 0;
    trace_event_id_t each;
    while (!p17_posix_trace_eventtypelist_getnext_id(t, &each, &none) && !none) types++;
    CHECK(types == 11, "type list %d", types);
    p17_posix_trace_stop(t);
    struct posix_trace_status_info st;
    CHECK(!p17_posix_trace_get_status(t, &st) && st.posix_stream_status == POSIX_TRACE_SUSPENDED, "status");
    CHECK(!p17_posix_trace_clear(t) && take(t) == -1, "clear");
    CHECK(!p17_posix_trace_shutdown(t) && p17_posix_trace_start(t) == EINVAL, "shutdown");

    /* a small looping stream drops the oldest events; an until-full stream drops the newest */
    for (int policy = POSIX_TRACE_LOOP; policy <= POSIX_TRACE_UNTIL_FULL; policy++) {
        p17_posix_trace_attr_init(&a);
        p17_posix_trace_attr_setstreamsize(&a, 600);
        p17_posix_trace_attr_setmaxdatasize(&a, 4);
        p17_posix_trace_attr_setstreamfullpolicy(&a, policy);
        p17_posix_trace_create(0, &a, &t);
        p17_posix_trace_start(t);
        for (int i = 0; i < 100; i++) p17_posix_trace_event(e1, &i, sizeof i);
        CHECK(!p17_posix_trace_get_status(t, &st) && st.posix_stream_overrun_status == POSIX_TRACE_OVERRUN, "overrun");
        int first = -1, last = -1, id, v;
        while ((id = take(t)) >= 0) if (id == (int)e1) { memcpy(&v, data, 4); if (first < 0) first = v; last = v; }
        if (policy == POSIX_TRACE_LOOP) CHECK(first > 0 && last == 99, "loop keeps the newest: %d..%d", first, last);
        else CHECK(first == 0 && last < 99, "until-full keeps the oldest: %d..%d", first, last);
        p17_posix_trace_shutdown(t);
    }
    /* log and read back */
    int fd = open("build/test/trace.log", O_RDWR | O_CREAT | O_TRUNC, 0600);
    CHECK(!p17_posix_trace_create_withlog(0, NULL, fd, &t), "create with log");
    p17_posix_trace_start(t);
    p17_posix_trace_event(e2, "logged", 7);
    CHECK(!p17_posix_trace_flush(t), "flush");
    p17_posix_trace_event(e1, "later", 6);
    CHECK(!p17_posix_trace_shutdown(t), "shutdown with log");
    CHECK(!p17_posix_trace_open(fd, &log), "open log");
    for (int pass = 0; pass < 2; pass++) {
        int ids[8], n = 0;
        while (!p17_posix_trace_getnext_event(log, &info, data, sizeof data, &len, &none) && !none && n < 8) {
            ids[n++] = (int)info.posix_event_id;
            if (info.posix_event_id == e2) CHECK(!strcmp(data, "logged"), "logged data");
        }
        CHECK(n == 4 && ids[0] == POSIX_TRACE_START && ids[1] == (int)e2 && ids[2] == (int)e1 && ids[3] == POSIX_TRACE_STOP, "log content %d", n);
        CHECK(!p17_posix_trace_rewind(log), "rewind");
    }
    CHECK(!p17_posix_trace_eventid_get_name(log, e2, name) && !strcmp(name, "beta"), "name from log");
    CHECK(!p17_posix_trace_close(log) && p17_posix_trace_close(log) == EINVAL, "close");
    DONE();
}
