#!/usr/bin/env python3
"""Echange sur disque : un disque vierge de 256 Mo, 128 Mo de memoire, tests/essai_echange.
Usage : python3 tests/echange.py [--iso build/posix-noyau.iso]"""
import os, re, select, subprocess, sys, tempfile, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]

def passe(sata, tours):
    with tempfile.TemporaryDirectory() as d:
        img = os.path.join(d, "disque.img")
        with open(img, "wb") as f:
            f.truncate(256 << 20)
        branche = ["-drive", f"file={img},format=raw,if=ide"] if not sata else \
            ["-device", "ahci,id=ahci", "-drive", f"id=d0,if=none,format=raw,file={img}", "-device", "ide-hd,drive=d0,bus=ahci.0"]
        q = subprocess.Popen(["qemu-system-x86_64", "-m", "128", *cible, "-nographic", "-no-reboot",
                              *branche], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        j = b""

        def jusqu_a(motif, delai):
            nonlocal j
            fin = time.time() + delai
            while time.time() < fin:
                if motif in j:
                    return True
                if select.select([q.stdout], [], [], 0.1)[0]:
                    morceau = os.read(q.stdout.fileno(), 4096)
                    if not morceau:
                        return False
                    j += morceau
            return False

        try:
            jusqu_a(b"OSP:/# ", 60)
            for tour in range(1, tours + 1):          # trois fois : les cases perdues s'accumuleraient
                q.stdin.write(b"essai_echange; etat; echo fin-$((%d+10))\n" % tour); q.stdin.flush()
                jusqu_a(b"\nfin-%d" % (tour + 10), 600)
        finally:
            q.kill()
        s = j.decode(errors="replace").replace("\r", "")
    return s


s = passe(False, 3)
print("\n".join(l for l in s.split("\n") if l.startswith(("OK", "ECHEC", "essai_echange", "memoire", "echange"))))
prises = [int(t) - int(l) for l, t in re.findall(r"echange : (\d+) cases libres sur (\d+)", s)]
print("cases prises apres chaque tour :", prises)
bon = s.count("essai_echange : reussi") == 3 and len(prises) == 3 and prises[2] <= prises[0] + 50
print("disque SATA")
t = passe(True, 1)
print("\n".join(l for l in t.split("\n") if l.startswith(("OK", "ECHEC", "essai_echange", "[noyau] disque"))))
bon = bon and "disque SATA" in t and "essai_echange : reussi" in t
sys.exit(0 if bon else 1)
