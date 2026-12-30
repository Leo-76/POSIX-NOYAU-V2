# cible "iso" : l'image est fabriquee par release/
iso: all
	@$(MAKE) --no-print-directory -C $(TOP)/release
.PHONY: iso
