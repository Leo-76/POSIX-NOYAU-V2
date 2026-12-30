/* Fig 10.29: the reliable sleep */
#include "apue.h"
int main(void)
{
    time_t t = time(NULL);
    unsigned int left = apue_sleep(1);
    printf("slept %ld s, %u left\n", (long)(time(NULL) - t), left);
    return 0;
}
