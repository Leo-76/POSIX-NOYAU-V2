/* <unistd.h>; every function is prefixed with px_. */
#ifndef PX_CRYPT_H
#define PX_CRYPT_H


void px_setkey(const char *key);
void px_encrypt(char block[64], int edflag);
char *px_crypt(const char *key, const char *salt);

#endif
