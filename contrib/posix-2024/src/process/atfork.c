/* Handlers run by px_fork. */
#include "atfork.h"

struct px_atfork px_atfork_list[PX_ATFORK_MAX];
int px_atfork_count;
