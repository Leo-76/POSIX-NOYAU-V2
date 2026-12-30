/* feupdateenv - POSIX.1-2024, <fenv.h> */
#include "px_fenv.h"
#include "env.h"

int px_feupdateenv(const px_fenv_t *env)
{
    int raised = px_fetestexcept(FE_ALL_EXCEPT);

    px_fesetenv(env);
    return px_feraiseexcept(raised);
}
