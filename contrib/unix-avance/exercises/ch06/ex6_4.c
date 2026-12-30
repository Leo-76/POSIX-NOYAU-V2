/* Ex. 6.4: the latest time a time_t holds */
#include "apue.h"
#include <stdint.h>
int main(void)
{
    time_t max = sizeof(time_t) == 8 ? (time_t)INT64_MAX : (time_t)INT32_MAX;
    struct tm *tm = gmtime(&max);
    printf("time_t: %zu bytes, max %lld\n", sizeof max, (long long)max);
    if (tm != NULL)
        printf("that is the year %d\n", tm->tm_year + 1900);
    else
        printf("gmtime: %s (the year does not fit in an int)\n", strerror(errno));
    time_t last32 = INT32_MAX;
    printf("a signed 32-bit counter ends on %s", asctime(gmtime(&last32)));
    return 0;
}
