/* POSIX.1e-style ACL evaluation, MAC labels, capability rights (ch. 5). */
#include <stddef.h>
#include <stdint.h>
enum { A_X = 1, A_W = 2, A_R = 4 };
enum tag { ACL_USER_OBJ, ACL_USER, ACL_GROUP_OBJ, ACL_GROUP, ACL_MASK, ACL_OTHER };
struct ace { enum tag tag; unsigned id; unsigned perm; };
struct cred { unsigned uid; const unsigned *groups; size_t ngroups; };
int acl_allows(const struct ace *a, size_t n, unsigned owner, unsigned group, const struct cred *c, unsigned want);
/* Biba-like integrity plus MLS-like secrecy: no read up, no write down. */
struct label { int level; uint32_t compartments; };
int mac_allows(struct label subj, struct label obj, unsigned want);
/* Capability descriptors: rights can only shrink. */
int cap_limit(uint64_t *rights, uint64_t newr);
