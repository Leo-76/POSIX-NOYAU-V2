# lot 5 : demarrage UEFI et console dessinee dans le tampon d'image
exec(open(os.path.join(racine, "tests/ajouts/ecran.py"), encoding="utf-8").read())

_firmware = "/usr/share/ovmf/OVMF.fd"
_image = os.path.join(racine, "build/posix-noyau.iso")
if not os.path.exists(_firmware) or not os.path.exists(_image):
    print("SAUTE UEFI : il faut OVMF et build/posix-noyau.iso")
else:
    _mon = tempfile.mktemp()
    _uefi = Machine(_image, ["-m", "256", "-bios", _firmware, "-monitor", "unix:%s,server,nowait" % _mon])
    _menu = _uefi.attend(b"BdsDxe: starting", 60)
    _vu, _fin = "", time.time() + 30
    while _menu and "marrer normalement" not in _vu and time.time() < _fin:     # le menu ne dit rien sur la liaison serie
        time.sleep(0.5)
        _vu = "\n".join(lignes(racine, capture(_mon)))
    verifie("UEFI : le menu de demarrage est dessine", "marrer normalement" in _vu, _vu)
    verifie("UEFI : le noyau demarre jusqu'au shell", _uefi.demarre(60))
    _sortie, _code = _uefi.lance("printf '\\033[2J\\033[H'; echo 'ECRAN abcXYZ 0123 {|}~'")
    time.sleep(0.5)
    _vu = "\n".join(lignes(racine, capture(_mon)))
    verifie("UEFI : le texte du shell se lit a l'ecran", _code == 0 and "ECRAN abcXYZ 0123 {|}~" in _vu, _vu)
    _sortie, _code = _uefi.lance("free 2>/dev/null || cat /proc/meminfo 2>/dev/null; echo vivant")
    verifie("UEFI : la machine repond encore", "vivant" in _sortie, _sortie)
    _uefi.arrete()
