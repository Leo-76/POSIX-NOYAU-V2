/* The subset of the Internet Printing Protocol used by print and printd. */
#ifndef IPP_H
#define IPP_H
#include "apue.h"
#include <stdint.h>

#define OP_PRINT_JOB             0x02
#define OP_GET_PRINTER_ATTRS     0x0b
#define TAG_OPERATION_ATTR 0x01
#define TAG_JOB_ATTR       0x02
#define TAG_END_OF_ATTR    0x03
#define TAG_ENUM     0x23
#define TAG_NAME     0x42
#define TAG_KEYWORD  0x44
#define TAG_URI      0x45
#define TAG_CHARSET  0x47
#define TAG_LANGUAGE 0x48
#define TAG_MIMETYPE 0x49
#define ORIENT_PORTRAIT  3
#define ORIENT_LANDSCAPE 4

/* request from print to printd, then printd's answer; integers in network order */
struct printreq {
    uint32_t size;
    uint32_t flags;             /* PR_* */
    char usernm[64];
    char jobnm[256];
    char printer[32];           /* empty: the default one */
};
#define PR_TEXT      0x01
#define PR_DUPLEX    0x02
#define PR_LANDSCAPE 0x04
#define PR_PORTRAIT  0x08

struct printresp {
    uint32_t retcode;           /* 0 or an errno value */
    uint32_t jobid;
    char msg[256];
};

/* error status codes of RFC 8011 */
static inline const char *ipp_strerror(unsigned code)
{
    static const char *const client[] = {
        "bad request", "forbidden", "not authenticated", "not authorized", "not possible",
        "timeout", "not found", "gone", "request entity too large", "request value too long",
        "document format not supported", "attributes or values not supported",
        "URI scheme not supported", "charset not supported", "conflicting attributes",
        "compression not supported", "compression error", "document format error",
        "document access error" };
    static const char *const server[] = {
        "internal error", "operation not supported", "service unavailable",
        "version not supported", "device error", "temporary error", "not accepting jobs",
        "server busy", "job canceled", "multiple document jobs not supported" };
    if (code < 0x100)
        return "success";
    if (code >= 0x400 && code - 0x400 < sizeof client / sizeof *client)
        return client[code - 0x400];
    if (code >= 0x500 && code - 0x500 < sizeof server / sizeof *server)
        return server[code - 0x500];
    return "unknown error";
}
#endif
