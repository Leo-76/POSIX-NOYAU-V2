/* statfs_convert - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/vfs.h>

/* Fills a statvfs from the kernel's statfs. */
void px_statfs_convert(const struct statfs *in, struct statvfs *out)
{
    memset(out, 0, sizeof *out);
    out->f_bsize = (unsigned long)in->f_bsize;
    out->f_frsize = (unsigned long)(in->f_frsize != 0 ? in->f_frsize : in->f_bsize);
    out->f_blocks = in->f_blocks;
    out->f_bfree = in->f_bfree;
    out->f_bavail = in->f_bavail;
    out->f_files = in->f_files;
    out->f_ffree = out->f_favail = in->f_ffree;
    memcpy(&out->f_fsid, &in->f_fsid, sizeof in->f_fsid < sizeof out->f_fsid ? sizeof in->f_fsid : sizeof out->f_fsid);
    out->f_flag = (unsigned long)in->f_flags & ~0x20UL;     /* drop ST_VALID */
    out->f_namemax = (unsigned long)in->f_namelen;
}
