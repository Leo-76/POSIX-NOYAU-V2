# POSIX-NOYAU : construit la bibliotheque, les commandes, puis le noyau qui les incorpore
TOP = .
include $(TOP)/share/mk/bsd.own.mk

COMMANDES = bin sbin usr.bin usr.sbin gnu xnu bsd hybride secure packages games libexec rescue cddl tests

.DEFAULT_GOAL := all
all:
	@$(MAKE) --no-print-directory -C lib
	@$(MAKE) --no-print-directory LIBS_OK=1 commandes
	@$(MAKE) --no-print-directory -C share
	@$(MAKE) --no-print-directory -C sys
	@$(MAKE) --no-print-directory -C stand
commandes: $(COMMANDES)
$(COMMANDES):
	@$(MAKE) --no-print-directory -C $@

# run, run-disque, test et iso sont decrites dans targets/
include $(TOP)/targets/amd64/qemu.mk
include $(TOP)/targets/pseudo/test.mk
include $(TOP)/targets/pseudo/iso.mk
clean:
	rm -rf $(B)
.PHONY: all commandes $(COMMANDES) clean
