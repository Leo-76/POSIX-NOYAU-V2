/* fmtmsg - POSIX.1-2024, <fmtmsg.h> */
#include <fcntl.h>
#include <fmtmsg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "px_fmtmsg.h"

enum { M_LABEL = 1, M_SEVERITY = 2, M_TEXT = 4, M_ACTION = 8, M_TAG = 16, M_ALL = 31 };

/* The components of MSGVERB, or all of them if it is absent or malformed. */
static int wanted(void)
{
    static const char *const keys[] = {"label", "severity", "text", "action", "tag"};
    const char *v = getenv("MSGVERB");
    int mask = 0;

    while (v != NULL && *v != '\0') {
        size_t n = strcspn(v, ":");
        int i = 0;

        while (i < 5 && !(strlen(keys[i]) == n && memcmp(keys[i], v, n) == 0))
            i++;
        if (i == 5)
            return M_ALL;
        mask |= 1 << i;
        v += n + (v[n] == ':');
    }
    return mask != 0 ? mask : M_ALL;
}

static const char *severity_name(int severity)
{
    switch (severity) {
    case MM_HALT:    return "HALT";
    case MM_ERROR:   return "ERROR";
    case MM_WARNING: return "WARNING";
    case MM_INFO:    return "INFO";
    default:         return NULL;
    }
}

static int emit(int fd, int mask, const char *label, const char *severity,
                const char *text, const char *action, const char *tag)
{
    int lab = (mask & M_LABEL) && label != NULL, sev = (mask & M_SEVERITY) && severity != NULL;
    int txt = (mask & M_TEXT) && text != NULL, act = (mask & M_ACTION) && action != NULL;
    int tg = (mask & M_TAG) && tag != NULL;
    char line[2048];
    int n = snprintf(line, sizeof line, "%s%s%s%s%s%s%s%s%s%s%s\n",
        lab ? label : "", lab && (sev || txt || act || tg) ? ": " : "",
        sev ? severity : "", sev && (txt || act || tg) ? ": " : "",
        txt ? text : "", txt && (act || tg) ? "\n" : "",
        act ? "TO FIX: " : "", act ? action : "", act && tg ? "  " : "",
        tg ? tag : "", "");

    if (n < 0)
        return -1;
    if ((size_t)n >= sizeof line)
        n = sizeof line - 1;
    return write(fd, line, (size_t)n) == n ? 0 : -1;
}

int px_fmtmsg(long classification, const char *label, int severity, const char *text,
              const char *action, const char *tag)
{
    const char *name = severity == MM_NOSEV ? NULL : severity_name(severity);
    int failed_stderr = 0, failed_console = 0;

    if (label != NULL) {                    /* "xxx:yyy", at most 10 and 14 bytes */
        const char *colon = strchr(label, ':');

        if (colon == NULL || colon - label > 10 || strlen(colon + 1) > 14)
            return MM_NOTOK;
    }
    if (severity != MM_NOSEV && name == NULL)
        return MM_NOTOK;
    if (classification & MM_PRINT)
        failed_stderr = emit(STDERR_FILENO, wanted(), label, name, text, action, tag) != 0;
    if (classification & MM_CONSOLE) {
        int fd = open("/dev/console", O_WRONLY | O_NOCTTY | O_CLOEXEC);

        failed_console = fd < 0 || emit(fd, M_ALL, label, name, text, action, tag) != 0;
        if (fd >= 0)
            close(fd);
    }
    if (failed_stderr && failed_console)
        return MM_NOTOK;
    return failed_stderr ? MM_NOMSG : failed_console ? MM_NOCON : MM_OK;
}
