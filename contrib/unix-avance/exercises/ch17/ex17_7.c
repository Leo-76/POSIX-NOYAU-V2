/* Ex. 17.7: two descriptors in one sendmsg: one array, or two control messages */
#include "apue.h"
static void try(int two_headers)
{
    int sp[2], p[2];
    if (fd_pipe(sp) < 0 || pipe(p) < 0) err_sys("setup");
    char c = 'x';
    struct iovec iov = { &c, 1 };
    union { struct cmsghdr h; char space[2 * CMSG_SPACE(2 * sizeof(int))]; } u;
    memset(&u, 0, sizeof u);
    struct msghdr m = { .msg_iov = &iov, .msg_iovlen = 1, .msg_control = u.space };
    int each = two_headers ? 1 : 2;
    m.msg_controllen = (two_headers ? 2 : 1) * CMSG_SPACE(each * sizeof(int));
    struct cmsghdr *h = CMSG_FIRSTHDR(&m);
    for (int i = 0; h != NULL && i < 2; i += each, h = CMSG_NXTHDR(&m, h)) {
        h->cmsg_level = SOL_SOCKET;
        h->cmsg_type = SCM_RIGHTS;
        h->cmsg_len = CMSG_LEN(each * sizeof(int));
        memcpy(CMSG_DATA(h), &p[i], each * sizeof(int));
    }
    const char *how = two_headers ? "two headers" : "one array";
    if (sendmsg(sp[0], &m, 0) != 1) {
        printf("%s: send refused (%s)\n", how, strerror(errno));
    } else {
        union { struct cmsghdr h; char space[4 * CMSG_SPACE(2 * sizeof(int))]; } in;
        struct msghdr r = { .msg_iov = &iov, .msg_iovlen = 1,
                            .msg_control = in.space, .msg_controllen = sizeof in.space };
        if (recvmsg(sp[1], &r, 0) != 1) err_sys("recvmsg");
        int got = 0;
        for (h = CMSG_FIRSTHDR(&r); h != NULL; h = CMSG_NXTHDR(&r, h))
            if (h->cmsg_type == SCM_RIGHTS)
                got += (int)((h->cmsg_len - CMSG_LEN(0)) / sizeof(int));
        printf("%s: received %d descriptors\n", how, got);
    }
}
int main(void) { try(0); try(1); return 0; }
