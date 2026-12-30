#include "py/mpconfig.h"
#include <errno.h>
/* refait l'appel interrompu par un signal */
#define MP_HAL_RETRY_SYSCALL(ret, syscall, raise) \
    { for (;;) { MP_THREAD_GIL_EXIT(); ret = syscall; MP_THREAD_GIL_ENTER(); \
        if (ret == -1) { int err = errno; if (err == EINTR) { mp_handle_pending(true); continue; } raise; } \
        break; } }
