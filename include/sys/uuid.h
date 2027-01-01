/* uuidgen(2) ; les 16 octets dans l'ordre d'ecriture, non compatible binaire avec FreeBSD */
#ifndef SYS_UUID_H
#define SYS_UUID_H
#define UUID_MAX 2048
struct uuid { unsigned char o[16]; };
int uuidgen(struct uuid *store, int count);
#endif
