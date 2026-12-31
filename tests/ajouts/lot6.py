# lot 6 : clavier et souris USB. Sans controleur PS/2 (i8042=off), les frappes ne peuvent venir que de l'USB.
_mon = tempfile.mktemp()


def _moniteur(*ordres):
    s = socket.socket(socket.AF_UNIX)
    s.connect(_mon)
    for o in ordres:
        s.sendall((o + "\n").encode())
        time.sleep(0.15)
    time.sleep(0.3)
    s.close()


_usb = Machine(iso, ["-machine", "pc,i8042=off", "-device", "qemu-xhci", "-device", "usb-kbd", "-device", "usb-mouse",
                     "-monitor", "unix:%s,server,nowait" % _mon])
verifie("USB : la machine demarre sans controleur PS/2", _usb.demarre(60))
_sortie, _code = _usb.lance("cat /dev/usb")
verifie("USB : clavier et souris reconnus", " clavier" in _sortie and " souris" in _sortie, _sortie)


def _frappe(*noms):
    _usb.journal = b""
    _usb.tape("read k; echo \"lu=[$k]\"\n")
    time.sleep(0.5)
    _moniteur(*["sendkey " + n for n in noms])
    _usb.attend(b"lu=[", 10)
    _usb.attend(b"# ", 5)
    return _usb.journal.decode("latin-1")


# le noyau demarre en AZERTY : la touche physique "q" de QEMU donne "a"
_recu = _frappe("q", "w", "1", "shift-1", "spc", "shift-b", "ret")
verifie("USB : lettres, chiffres et majuscules en AZERTY", "lu=[az&1 B]" in _recu, _recu)
_recu = _frappe("x", "backspace", "c", "ret")
verifie("USB : effacement", "lu=[c]" in _recu, _recu)

_usb.journal = b""
_usb.tape("cat >/tmp/r\n")
time.sleep(0.5)
_moniteur("sendkey v 1500", "sendkey ret", "sendkey ctrl-d")
time.sleep(2)
_moniteur("sendkey ctrl-d")
_usb.attend(b"# ", 10)
_sortie, _code = _usb.lance("grep -c 'vvvvvvvv' /tmp/r")
verifie("USB : une touche maintenue se repete", _code == 0, _usb.journal.decode("latin-1"))

_usb.journal = b""
_usb.tape("souris -n 2\n")
time.sleep(0.5)
_moniteur("mouse_move 15 -7", "mouse_button 1")
_usb.attend(b"boutons=100", 10)
_usb.attend(b"# ", 5)
_recu = _usb.journal.decode("latin-1")
verifie("USB : mouvement et bouton de la souris", "x=15 y=-7 boutons=000" in _recu and "boutons=100" in _recu, _recu)
_moniteur("mouse_button 0")
essai("souris : usage", "souris -n 0", "usage", code=2)
_usb.arrete()

if os.path.exists(_firmware) and os.path.exists(_image):   # sous UEFI, le controleur est d'abord au micrologiciel
    _mon = tempfile.mktemp()
    _usb = Machine(_image, ["-m", "256", "-bios", _firmware, "-machine", "pc,i8042=off", "-device", "qemu-xhci",
                            "-device", "usb-kbd", "-monitor", "unix:%s,server,nowait" % _mon])
    verifie("UEFI + USB : la machine demarre", _usb.demarre(90))
    time.sleep(1)
    _recu = _frappe("o", "k", "ret")
    verifie("UEFI + USB : le clavier repond", "lu=[ok]" in _recu, _recu)
    _vu = "\n".join(lignes(racine, capture(_mon)))
    verifie("UEFI + USB : la frappe s'affiche a l'ecran", "lu=[ok]" in _vu, _vu)
    _usb.arrete()

# plusieurs controleurs USB, comme sur une carte mere : le clavier est sur le second
_deux = Machine(iso, ["-machine", "pc,i8042=off", "-device", "qemu-xhci,id=a", "-device", "usb-mouse,bus=a.0",
                      "-device", "qemu-xhci,id=b", "-device", "usb-kbd,bus=b.0"])
verifie("USB : deux controleurs, la machine demarre", _deux.demarre(60))
_sortie, _code = _deux.lance("cat /dev/usb")
verifie("USB : la souris du premier et le clavier du second sont vus", "clavier" in _sortie and "souris" in _sortie, _sortie)
_deux.arrete()
