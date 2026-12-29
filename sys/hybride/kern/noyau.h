#ifndef NOYAU_H
#define NOYAU_H
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include "../import/design/callout.h"

static inline void outb(uint16_t p, uint8_t v) { __asm__ volatile("outb %0,%1" : : "a"(v), "Nd"(p)); }
static inline void outw(uint16_t p, uint16_t v) { __asm__ volatile("outw %0,%1" : : "a"(v), "Nd"(p)); }
static inline void outl(uint16_t p, uint32_t v) { __asm__ volatile("outl %0,%1" : : "a"(v), "Nd"(p)); }
static inline uint8_t inb(uint16_t p) { uint8_t v; __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline uint16_t inw(uint16_t p) { uint16_t v; __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline uint32_t inl(uint16_t p) { uint32_t v; __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"(p)); return v; }

struct cadre_trap {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t num, err, rip, cs, rflags, rsp, ss;
};

/* console.c */
void console_init(void);
void serie_car(char c);
void serie_ecrit(const char *s, size_t n);
int  serie_lit(void);                       /* -1 : rien */
void kprintf(const char *f, ...) __attribute__((format(printf, 1, 2)));
int  ksnprintf(char *d, size_t max, const char *f, ...) __attribute__((format(printf, 3, 4)));
_Noreturn void panique(const char *f, ...);
_Noreturn void eteindre(int code);

/* trap.c */
void trap_init(void);
void trap_pile_noyau(uint64_t sommet);
void trap_irq_active(int irq);
extern volatile uint64_t tics;              /* 100 par seconde */
extern struct wheel roue;                   /* minuteries (import/design/callout) */
#define HZ 100
#endif
