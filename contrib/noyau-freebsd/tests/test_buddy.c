#include "t.h"
#include "buddy.h"
int main(void) {
    static struct buddy b; int got[BD_PAGES];
    buddy_init(&b);
    for (int i = 0; i < BD_PAGES; i++) CHECK((got[i] = buddy_alloc(&b, 0)) >= 0);
    CHECK(buddy_alloc(&b, 0) == -1);
    for (int i = 0; i < BD_PAGES; i += 2) CHECK(buddy_free(&b, got[i]) == 0);
    CHECK(buddy_alloc(&b, 1) == -1);
    for (int i = 1; i < BD_PAGES; i += 2) CHECK(buddy_free(&b, got[i]) == 0);
    CHECK(buddy_free(&b, got[1]) == -1);
    CHECK(buddy_alloc(&b, BD_MAXORDER) == 0);
    return 0;
}
