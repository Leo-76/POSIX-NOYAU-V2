# le noyau, qui incorpore les programmes et les installe au demarrage
TOP = ..
include $(TOP)/share/mk/bsd.own.mk

KFLAGS = $(COMMUN) -iquote $(TOP)/include -iquote sys -iquote osfmk/ipc -mgeneral-regs-only -mcmodel=kernel -fno-tree-loop-distribute-patterns
# /bin, dans l'ordre d'installation
PROGS = init sh boite essais newgrp planif essai_if essai_fp vi essai_vi essai_reseau essai_base c17 essai_c17 python \
        ar nm strip m4 patch make awk lex yacc cflow ctags cxref essai_devt essai_plus ipcs ipcrm essai_noyau \
        sha256sum sha512sum chiffre passwd su login host netstat paquet essai_crypto trace psh pdp11 man tzsel ldate kbdmap base64 json ping bip souris outils7 jeux ifconfig dhclient nc as ld disques compta adb prof lint texte liaison f77 iconv gencat sccs mailx localedef lp tac shuf stat sw_vers sysctl vm_stat hostinfo zprint cpustat kenv pagesize lsmp vmmap taskinfo jot lam rs nproc md5sum sha1sum truncate printenv whoami mktemp hostname groups uptime column hexdump dmesg pgrep pkill killall getopt uuidgen proccontrol ktrace kdump procstat whereis colrm fsync pwait domainname reboot shutdown fsck less lockf cpio gzip script top users number caesar pom chroot daemon adduser service nologin vipw syslogd zdump getfattr setfattr flock inotifywait essai_lib essai_systeme essai_noyau2 essai_echange etat test fmt install sdiff unifdef vis unvis soelim ident shar getent apply w vmstat lastcomm limits locate leave ministat pciconf mtree sysrc periodic newsyslog rcorder ncal fetch whois dtrace
# programmes installes hors de /bin : chemin dans build/, installes sous /usr
LIBEXEC = $(addprefix libexec/,getty atrun fingerd mail.local)
RESCUE = rescue/rescue
HORS_BIN = $(foreach p,$(LIBEXEC),/usr/$(p)=$(B)/$(p)) /$(RESCUE)=$(B)/$(RESCUE)
SOURCES_C17 = $(wildcard $(TOP)/tests/c17/*)
SOURCES_DEVT = $(wildcard $(TOP)/tests/devt/*)
SOURCES_EXEMPLES = $(wildcard $(TOP)/exemples/*)
SOURCES_SHARE = $(B)/share/zoneinfo/zones.tab \
        $(patsubst $(TOP)/share/%,$(B)/share/%,$(wildcard $(TOP)/share/locale/*.loc $(TOP)/share/claviers/*.kbd $(TOP)/share/dict/* $(TOP)/share/misc/* $(TOP)/share/learn/*/*))
ARCHIVES = $(addprefix $(B)/,libl.a liby.a libcodec.a libjson.a libini.a libreseau.a libson.a libv7.a libutil.a libsbuf.a libmd.a libexecinfo.a libcalendar.a libfetch.a)
SOURCES_ETC = $(wildcard $(TOP)/etc/rc.conf $(TOP)/etc/newsyslog.conf $(TOP)/etc/defaults/* $(TOP)/etc/periodic/*/*)
PAGES = $(wildcard $(TOP)/share/man/man1/*.1 $(TOP)/gnu/share/man/man1/*.1 $(TOP)/xnu/share/man/man1/*.1 $(TOP)/bsd/share/man/man1/*.1 $(TOP)/hybride/share/man/man1/*.1)
ETC = $(addprefix $(TOP)/etc/,passwd group hosts networks protocols services motd aide shadow at.deny cron.deny resolv.conf syslog.conf rc.d/syslogd rc.d/cron rc ttys shells)
# l'ordre des objets est celui de l'edition des liens
KOBJ = $(addprefix $(B)/k/,boot.o trap.o main.o lib.o mm.o proc.o signal.o fs.o file.o tty.o ecran.o exec.o syscall.o verrou.o menu.o temps.o mmap.o trace.o entropie.o sha256.o fil.o sock.o ata.o disque.o etc.o binaires.o pilotes.o pci.o clavier.o sata.o nvme.o reseau.o rtl8168.o son.o usb.o disque_brut.o compta.o debogue.o serie.o subr_msgbuf.o kern_sysctl.o host.o kern_event.o mach_factor.o gsync.o pc_sample.o processor.o zalloc_info.o kern_environment.o kern_uuid.o attente.o evenements.o memoire.o fichiers.o processus.o reseau_linux.o systeme.o xattr.o aiguillage.o buddy.o pidfd.o splice.o affinite.o kern_fork.o kern_descrip.o kern_prot.o kern_procctl.o kern_ktrace.o kern_umtx.o kern_proc.o ipc_port.o mach_msg.o clock.o sync_sema.o task.o vm_region.o ipc_info.o kern_mib.o lp.o sysv_ipc.o sysv_msg.o sysv_sem.o sysv_shm.o vfs_lookup.o vfs_syscalls.o sys_generic.o sys_pipe.o sys_sched.o kern_sig.o kern_time.o kern_exit.o kern_exec.o kern_mman.o kern_resource.o kern_xxx.o proc_info.o randomdev.o)

vpath %.c kern libkern compat/linux vm fs net dev bsd/kern bsd/vfs bsd/dev/random osfmk/kern osfmk/ipc osfmk/vm
vpath %.S amd64

.DEFAULT_GOAL := all
all: $(B)/noyau.elf

$(B)/k/%.o: %.c sys/k.h $(TOP)/include/abi.h $(TOP)/include/sys/event.h $(TOP)/include/mach/mach_host.h $(TOP)/include/mach/message.h $(TOP)/include/mach/gsync.h $(TOP)/include/mach/pc_sample.h $(TOP)/include/gnu_linux.h compat/linux/linux.h $(wildcard libkern/*.c) $(TOP)/include/sys/unistd.h $(TOP)/include/sys/procctl.h $(TOP)/include/sys/ktrace.h $(TOP)/include/sys/umtx.h $(TOP)/include/sys/user.h $(wildcard $(TOP)/include/mach/*.h) osfmk/ipc/ipc_port.h $(wildcard osfmk/*/*.c) dev/claviers.h dev/pilote.h $(TOP)/include/reseau_dev.h $(wildcard */*/*.c */*/*.h netinet/*) | $(B)/k
	$(CC) $(KFLAGS) -c $< -o $@
# SHA-256 de sys/crypto (aussi celui de libcrypto et libmd), compile comme le noyau
$(B)/k/sha256.o: crypto/sha256.c $(TOP)/include/crypto.h | $(B)/k
	$(CC) $(KFLAGS) -I$(TOP)/include -c $< -o $@
$(B)/k/%.o: %.S | $(B)/k
	$(CC) -c $< -o $@
$(B)/k/etc.o: $(ETC) $(TOP)/tools/incorpore_etc.sh | $(B)/k
	sh $(TOP)/tools/incorpore_etc.sh $(ETC) > $(B)/k/etc.S
	$(CC) -c $(B)/k/etc.S -o $@
$(B)/k/binaires.o: $(addprefix $(B)/bin/,$(PROGS)) $(addprefix $(B)/,$(LIBEXEC) $(RESCUE)) $(B)/f77.o $(B)/c17.o $(ARCHIVES) $(ENTETES) $(SOURCES_C17) $(SOURCES_DEVT) $(SOURCES_EXEMPLES) $(PAGES) $(SOURCES_SHARE) $(SOURCES_ETC) $(TOP)/tools/incorpore.sh | $(B)/k
	sh $(TOP)/tools/incorpore.sh $(TOP) $(B) "$(PROGS) $(HORS_BIN)" $(ENTETES) $(SOURCES_C17) $(SOURCES_DEVT) $(SOURCES_EXEMPLES) $(ARCHIVES) $(PAGES) $(SOURCES_SHARE) $(SOURCES_ETC) $(B)/f77.o $(B)/c17.o > $(B)/k/binaires.S
	$(CC) -c $(B)/k/binaires.S -o $@

$(B)/noyau64.elf: $(KOBJ) amd64/linker.ld
	$(LD) -z max-page-size=0x1000 -T amd64/linker.ld -o $@ $(KOBJ)
# Multiboot 1 exige une enveloppe ELF 32 bits
$(B)/noyau.elf: $(B)/noyau64.elf
	$(OBJCOPY) -O elf32-i386 $< $@
$(B)/k:
	mkdir -p $@
.PHONY: all
