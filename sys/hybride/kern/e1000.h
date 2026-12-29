#ifndef E1000_H
#define E1000_H
#include <stddef.h>
#include <stdint.h>
int  e1000_init(uint8_t mac[6]);                /* numero d'IRQ, ou -1 */
void e1000_emet(const uint8_t *trame, size_t n);
int  e1000_recoit(uint8_t *trame, size_t max);  /* longueur, 0 : rien */
void e1000_acquitte(void);
#endif
