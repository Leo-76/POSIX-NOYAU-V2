/* <mqueue.h>; every function is prefixed with px_. */
#ifndef PX_MQUEUE_H
#define PX_MQUEUE_H

#include <mqueue.h>
#include <signal.h>
#include <time.h>

int px_mq_close(mqd_t q);
int px_mq_getattr(mqd_t q, struct mq_attr *attr);
int px_mq_notify(mqd_t q, const struct sigevent *event);
mqd_t px_mq_open(const char *name, int oflag, ...);
ssize_t px_mq_receive(mqd_t q, char *msg, size_t len, unsigned *priority);
int px_mq_send(mqd_t q, const char *msg, size_t len, unsigned priority);
int px_mq_setattr(mqd_t q, const struct mq_attr *restrict attr, struct mq_attr *restrict old);
ssize_t px_mq_timedreceive(mqd_t q, char *restrict msg, size_t len, unsigned *restrict priority, const struct timespec *restrict deadline);
int px_mq_timedsend(mqd_t q, const char *msg, size_t len, unsigned priority, const struct timespec *deadline);
int px_mq_unlink(const char *name);

#endif
