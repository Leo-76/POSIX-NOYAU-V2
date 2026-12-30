#!/usr/bin/env python3
"""Echange sur disque : un disque vierge de 256 Mo, 128 Mo de memoire, tests/essai_echange.
Usage : python3 tests/echange.py [--iso build/posix-noyau.iso]"""
import os, re, select, subprocess, sys, tempfile, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]

with tempfile.TemporaryDirectory() as d:
    img = os.path.join(d, "disque.img")
    with open(img, "wb") as f:
        f.truncate(256 << 20)
    q = subprocess.Popen(["qemu-system-x86_64", "-m", "128", *cible, "-nographic", "-no-reboot",
                          "-drive", f"file={img},format=raw,if=ide"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    j = b""

    def jusqu_a(motif, delai):
        global j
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
        for tour in (1, 2, 3):          # trois fois : les cases perdues s'accumuleraient
            q.stdin.write(b"essai_echange; etat; echo fin-$((%d+10))\n" % tour); q.stdin.flush()
            jusqu_a(b"\nfin-%d" % (tour + 10), 600)
    finally:
        q.kill()
    s = j.decode(errors="replace").replace("\r", "")
print("\n".join(l for l in s.split("\n") if l.startswith(("OK", "ECHEC", "essai_echange", "memoire", "echange"))))
prises = [int(t) - int(l) for l, t in re.findall(r"echange : (\d+) cases libres sur (\d+)", s)]
print("cases prises apres chaque tour :", prises)
bon = s.count("essai_echange : reussi") == 3 and len(prises) == 3 and prises[2] <= prises[0] + 50
sys.exit(0 if bon else 1)
