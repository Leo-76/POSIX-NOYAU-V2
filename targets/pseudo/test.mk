# cible "test" : les essais automatiques sous QEMU
ESSAIS = essais sans_serie disque echange systeme ajouts exemples python shells
test: all
	@for e in $(ESSAIS); do echo "python3 tests/$$e.py"; python3 $(TOP)/tests/$$e.py || exit 1; done
.PHONY: test
