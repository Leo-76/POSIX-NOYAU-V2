# NOYAU-BSD : make, make test, make lancer
CC = x86_64-elf-gcc
LD = x86_64-elf-ld
OBJCOPY = x86_64-elf-objcopy
QEMU = qemu-system-x86_64
B = build

COMMUN = -std=gnu11 -O2 -g -Wall -Wextra -ffreestanding -fno-pie -fno-stack-protector -fno-builtin \
         -fno-tree-loop-distribute-patterns -mno-red-zone -mgeneral-regs-only -nostdinc -Iinclude \
         -isystem $(shell $(CC) -print-file-name=include)
KFLAGS = $(COMMUN) -mcmodel=small

PXNOMS = memcpy memmove memset memcmp memmem strlen strcmp strncmp strcpy strncpy strchr strrchr strstr \
         strspn strcspn strtok_r strlcpy stpcpy stpncpy isupper islower isdigit isspace isalpha isalnum isprint atoi strtol qsort qsort_r bsearch
PXFLAGS = $(foreach n,$(PXNOMS),-Dpx_$(n)=$(n)) -Ilib/libpx -w
PXOBJ = $(patsubst lib/libpx/%.c,$(B)/px/%.o,$(wildcard lib/libpx/*.c))

PROGS = init essais sh boite
# noms sous lesquels "boite" est installee dans /bin
BOITE = cat ls echo mkdir rm wc ps kill sleep sync arret etat ping http
UFLAGS = $(COMMUN) -Ilib/libu -Wno-unused-value
UCOMMUN = $(B)/u/lib/libu/crt.o $(B)/u/lib/libu/libu.o $(B)/u/lib/libformat/format.o $(PXOBJ)
BINS = $(PROGS:%=$(B)/bin/%)
vpath %.c bin/boite bin/sh sbin/init tests

KSRC = $(wildcard lib/libformat/*.c) $(wildcard sys/kern/*.c) $(wildcard sys/design/*.c) $(wildcard sys/bsd43/*.c) $(wildcard sys/netinet/*.c)
KOBJ = $(B)/k/sys/kern/amorce.o $(B)/k/sys/kern/trap_s.o $(patsubst %.c,$(B)/k/%.o,$(KSRC)) $(B)/programmes.o

all: $(B)/noyau.elf

$(B)/px/%.o: lib/libpx/%.c
	@mkdir -p $(@D)
	$(CC) $(COMMUN) $(PXFLAGS) -c -o $@ $<
$(B)/k/sys/kern/amorce.o: sys/kern/amorce.S
	@mkdir -p $(@D)
	$(CC) $(KFLAGS) -c -o $@ $<
$(B)/k/sys/kern/trap_s.o: sys/kern/trap.S
	@mkdir -p $(@D)
	$(CC) $(KFLAGS) -c -o $@ $<
$(B)/k/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(KFLAGS) -MMD -c -o $@ $<

$(B)/u/lib/libu/crt.o: lib/libu/crt.S
	@mkdir -p $(@D)
	$(CC) $(UFLAGS) -c -o $@ $<
$(B)/u/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(UFLAGS) -MMD -c -o $@ $<
$(B)/bin/%: $(B)/u/%.o $(UCOMMUN) lib/libu/user.ld
	@mkdir -p $(@D)
	$(LD) -z noexecstack -z max-page-size=4096 --gc-sections -s -T lib/libu/user.ld -o $@ $< $(UCOMMUN)

# les programmes sont incorpores au noyau
$(B)/programmes.S: Makefile
	@mkdir -p $(@D)
	@( echo '.section .rodata'; i=0; for p in $(PROGS); do i=$$((i+1)); \
	   printf 'n%d: .asciz "%s"\n.balign 16\nd%d: .incbin "%s"\nf%d:\n' $$i $$p $$i $(B)/bin/$$p $$i; done; \
	   echo '.balign 8'; echo '.global programmes'; echo 'programmes:'; i=0; for p in $(PROGS); do i=$$((i+1)); \
	   echo ".quad n$$i, d$$i, f$$i"; [ $$p = boite ] && b=$$i; done; \
	   j=0; for c in $(BOITE); do j=$$((j+1)); echo ".quad c$$j, d$$b, f$$b"; done; echo '.quad 0, 0, 0'; \
	   j=0; for c in $(BOITE); do j=$$((j+1)); echo "c$$j: .asciz \"$$c\""; done ) > $@
$(B)/programmes.o: $(B)/programmes.S $(BINS)
	$(CC) $(KFLAGS) -c -o $@ $<

# QEMU n'amorce en Multiboot qu'un ELF 32 bits : on change seulement l'enveloppe.
$(B)/noyau64.elf: $(KOBJ) $(PXOBJ) sys/kern/noyau.ld
	$(LD) -n -z noexecstack -T sys/kern/noyau.ld -o $@ $(KOBJ) $(PXOBJ)
$(B)/noyau.elf: $(B)/noyau64.elf
	$(OBJCOPY) -O elf32-i386 $< $@

test: all
	python3 -I tests/verifie.py $(B)
	python3 -I tests/limites.py $(B)
# console dans le terminal ; quitter : commande "arret", ou Ctrl-A puis X
lancer: all
	@test -f $(B)/disque.img || dd if=/dev/zero of=$(B)/disque.img bs=1048576 count=8 2>/dev/null
	$(QEMU) -m 256 -kernel $(B)/noyau.elf -nographic -no-reboot \
	  -drive file=$(B)/disque.img,format=raw,if=ide \
	  -netdev user,id=n,hostfwd=tcp:127.0.0.1:8007-:7,hostfwd=tcp:127.0.0.1:8080-:80 -device e1000,netdev=n,romfile=
clean:
	rm -rf $(B)
.SECONDARY:
-include $(shell find $(B) -name '*.d' 2>/dev/null)
.PHONY: all test clean lancer
