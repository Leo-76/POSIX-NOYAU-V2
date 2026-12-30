#include "t.h"
#include "boot.h"
static char log_[8];
static int rec(void *p) { strcat(log_, p); return 0; }
static int bad(void *p) { (void)p; return -1; }
int main(void) {
    struct sysinit v[] = {{3,0,rec,"d"},{1,2,rec,"b"},{2,0,rec,"c"},{1,1,rec,"a"},{4,0,bad,0},{5,0,rec,"z"}};
    CHECK(mi_startup(v, 6) == 4 && !strcmp(log_, "abcd"));
    return 0;
}
