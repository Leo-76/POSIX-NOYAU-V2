/* uuidgen(2) */
#include <sys/uuid.h>
int uuidgen(struct uuid *store, int count) { return (int)S3(uuidgen, store, count, 0); }
