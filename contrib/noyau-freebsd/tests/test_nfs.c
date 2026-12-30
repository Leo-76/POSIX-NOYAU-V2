#include "t.h"
#include "nfs.h"
static long op(void *p) { return ++*(int *)p; }
int main(void) {
    static struct drc d; int n = 0; struct lease l = {0};
    CHECK(drc_call(&d, 1, 9, op, &n) == 1 && drc_call(&d, 1, 9, op, &n) == 1 && n == 1);
    CHECK(drc_call(&d, 2, 9, op, &n) == 2);
    CHECK(lease_take(&l, 1, 100, 10) == 0 && lease_take(&l, 2, 105, 10) == -1);
    CHECK(lease_take(&l, 1, 108, 10) == 0 && lease_take(&l, 2, 118, 10) == 0);
    return 0;
}
