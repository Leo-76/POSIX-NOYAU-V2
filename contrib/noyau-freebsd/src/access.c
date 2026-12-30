#include "access.h"
static int in_group(const struct cred *c, unsigned g) {
    for (size_t i = 0; i < c->ngroups; i++) if (c->groups[i] == g) return 1;
    return 0;
}
int acl_allows(const struct ace *a, size_t n, unsigned owner, unsigned group, const struct cred *c, unsigned want) {
    unsigned mask = 7, other = 0;
    int matched = 0;
    for (size_t i = 0; i < n; i++) {
        if (a[i].tag == ACL_MASK) mask = a[i].perm;
        if (a[i].tag == ACL_OTHER) other = a[i].perm;
    }
    for (size_t i = 0; i < n; i++)
        if (a[i].tag == ACL_USER_OBJ && c->uid == owner) return (a[i].perm & want) == want;
    for (size_t i = 0; i < n; i++)
        if (a[i].tag == ACL_USER && c->uid == a[i].id) return (a[i].perm & mask & want) == want;
    for (size_t i = 0; i < n; i++) {
        if ((a[i].tag == ACL_GROUP_OBJ && in_group(c, group)) || (a[i].tag == ACL_GROUP && in_group(c, a[i].id))) {
            matched = 1;
            if ((a[i].perm & mask & want) == want) return 1;
        }
    }
    return !matched && (other & want) == want;
}
static int dominates(struct label a, struct label b) {
    return a.level >= b.level && (a.compartments & b.compartments) == b.compartments;
}
int mac_allows(struct label subj, struct label obj, unsigned want) {
    if ((want & (A_R | A_X)) && !dominates(subj, obj)) return 0;
    if ((want & A_W) && !dominates(obj, subj)) return 0;
    return 1;
}
int cap_limit(uint64_t *rights, uint64_t newr) {
    if (newr & ~*rights) return -1;
    *rights = newr;
    return 0;
}
