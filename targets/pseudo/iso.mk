# cible "iso" : l'image est fabriquee par release/
iso: all
	@$(MAKE) --no-print-directory -C $(TOP)/hybride CC="$(CC)" LD="$(LD)" OBJCOPY="$(OBJCOPY)"
	@$(MAKE) --no-print-directory -C $(TOP)/release
.PHONY: iso
