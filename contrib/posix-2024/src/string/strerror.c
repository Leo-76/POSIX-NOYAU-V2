/* strerror - POSIX.1-2024, <string.h> */
#include "px_string.h"
#include <errno.h>
#include <stdio.h>

/* Returns NULL for an unknown error number. */
static const char *message(int err)
{
    switch (err) {
    case 0: return "Success";
    case E2BIG: return "Argument list too long";
    case EACCES: return "Permission denied";
    case EADDRINUSE: return "Address already in use";
    case EADDRNOTAVAIL: return "Address not available";
    case EAFNOSUPPORT: return "Address family not supported";
    case EAGAIN: return "Resource temporarily unavailable";
    case EALREADY: return "Connection already in progress";
    case EBADF: return "Bad file descriptor";
    case EBADMSG: return "Bad message";
    case EBUSY: return "Device or resource busy";
    case ECANCELED: return "Operation canceled";
    case ECHILD: return "No child processes";
    case ECONNABORTED: return "Connection aborted";
    case ECONNREFUSED: return "Connection refused";
    case ECONNRESET: return "Connection reset";
    case EDEADLK: return "Resource deadlock avoided";
    case EDESTADDRREQ: return "Destination address required";
    case EDOM: return "Argument out of domain";
    case EDQUOT: return "Disk quota exceeded";
    case EEXIST: return "File exists";
    case EFAULT: return "Bad address";
    case EFBIG: return "File too large";
    case EHOSTUNREACH: return "Host is unreachable";
    case EIDRM: return "Identifier removed";
    case EILSEQ: return "Illegal byte sequence";
    case EINPROGRESS: return "Operation in progress";
    case EINTR: return "Interrupted function call";
    case EINVAL: return "Invalid argument";
    case EIO: return "Input/output error";
    case EISCONN: return "Socket is connected";
    case EISDIR: return "Is a directory";
    case ELOOP: return "Too many levels of symbolic links";
    case EMFILE: return "Too many open files";
    case EMLINK: return "Too many links";
    case EMSGSIZE: return "Message too large";
    case EMULTIHOP: return "Multihop attempted";
    case ENAMETOOLONG: return "File name too long";
    case ENETDOWN: return "Network is down";
    case ENETRESET: return "Connection aborted by network";
    case ENETUNREACH: return "Network unreachable";
    case ENFILE: return "Too many open files in system";
    case ENOBUFS: return "No buffer space available";
    case ENODEV: return "No such device";
    case ENOENT: return "No such file or directory";
    case ENOEXEC: return "Exec format error";
    case ENOLCK: return "No locks available";
    case ENOLINK: return "Link has been severed";
    case ENOMEM: return "Not enough memory";
    case ENOMSG: return "No message of the desired type";
    case ENOPROTOOPT: return "Protocol not available";
    case ENOSPC: return "No space left on device";
    case ENOSYS: return "Function not implemented";
    case ENOTCONN: return "Socket is not connected";
    case ENOTDIR: return "Not a directory";
    case ENOTEMPTY: return "Directory not empty";
    case ENOTRECOVERABLE: return "State not recoverable";
    case ENOTSOCK: return "Not a socket";
    case ENOTSUP: return "Not supported";
    case ENOTTY: return "Inappropriate I/O control operation";
    case ENXIO: return "No such device or address";
    case EOVERFLOW: return "Value too large for data type";
    case EOWNERDEAD: return "Previous owner died";
    case EPERM: return "Operation not permitted";
    case EPIPE: return "Broken pipe";
    case EPROTO: return "Protocol error";
    case EPROTONOSUPPORT: return "Protocol not supported";
    case EPROTOTYPE: return "Wrong protocol type for socket";
    case ERANGE: return "Result too large";
    case EROFS: return "Read-only file system";
    case ESPIPE: return "Invalid seek";
    case ESRCH: return "No such process";
    case ESTALE: return "Stale file handle";
    case ETIMEDOUT: return "Connection timed out";
    case ETXTBSY: return "Text file busy";
    case EXDEV: return "Cross-device link";
    default: return NULL;
    }
}

int px_strerror_r(int err, char *buf, size_t size)
{
    const char *msg = message(err);

    if (msg == NULL)
        return EINVAL;
    if (px_strlcpy(buf, msg, size) >= size)
        return ERANGE;
    return 0;
}

char *px_strerror(int err)
{
    static _Thread_local char unknown[32];
    const char *msg = message(err);

    if (msg != NULL)
        return (char *)msg;
    snprintf(unknown, sizeof unknown, "Unknown error %d", err);
    errno = EINVAL;
    return unknown;
}

char *px_strerror_l(int err, locale_t loc)
{
    (void)loc;
    return px_strerror(err);
}
