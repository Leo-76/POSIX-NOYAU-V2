/* <fmtmsg.h>; every function is prefixed with px_. */
#ifndef PX_FMTMSG_H
#define PX_FMTMSG_H

#include <fmtmsg.h>

int px_fmtmsg(long classification, const char *label, int severity, const char *text, const char *action, const char *tag);

#endif
