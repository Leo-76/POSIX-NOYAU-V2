#include "t.h"
#include "access.h"
int main(void) {
    struct ace acl[] = {{ACL_USER_OBJ,0,6},{ACL_USER,7,7},{ACL_GROUP_OBJ,0,4},{ACL_MASK,0,4},{ACL_OTHER,0,1}};
    unsigned g[] = {50};
    struct cred own = {1, 0, 0}, named = {7, 0, 0}, grp = {2, g, 1}, rest = {3, 0, 0};
    CHECK(acl_allows(acl, 5, 1, 50, &own, A_R | A_W));
    CHECK(acl_allows(acl, 5, 1, 50, &named, A_R) && !acl_allows(acl, 5, 1, 50, &named, A_W));
    CHECK(acl_allows(acl, 5, 1, 50, &grp, A_R) && !acl_allows(acl, 5, 1, 50, &grp, A_X));
    CHECK(acl_allows(acl, 5, 1, 50, &rest, A_X) && !acl_allows(acl, 5, 1, 50, &rest, A_R));
    struct label lo = {0, 0}, hi = {2, 1};
    CHECK(mac_allows(hi, lo, A_R) && !mac_allows(lo, hi, A_R));
    CHECK(mac_allows(lo, hi, A_W) && !mac_allows(hi, lo, A_W));
    uint64_t r = 7;
    CHECK(cap_limit(&r, 1) == 0 && cap_limit(&r, 3) == -1 && r == 1);
    return 0;
}
