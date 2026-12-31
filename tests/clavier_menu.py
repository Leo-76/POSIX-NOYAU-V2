#!/usr/bin/env python3
"""Regression : apres avoir valide le menu par Entree, le clavier PS/2 doit repondre (ISO, QEMU)."""
import os, subprocess, sys, tempfile, time
racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
journal = os.path.join(tempfile.mkdtemp(), "serie.log")


def demarre(choix, frappes):
    """Choisit l'entree du menu, tape les touches, rend ce que le port serie a recu."""
    serie = journal + choix
    q = subprocess.Popen(["qemu-system-x86_64", "-cdrom", os.path.join(racine, "build/posix-noyau.iso"), "-m", "128",
                          "-display", "none", "-serial", "file:" + serie, "-monitor", "stdio"],
                         stdin=subprocess.PIPE, stdout=subprocess.DEVNULL)

    def moniteur(c, pause=0.15):
        q.stdin.write((c + "\n").encode()); q.stdin.flush(); time.sleep(pause)

    time.sleep(6)
    moniteur("sendkey " + choix, 1)
    moniteur("sendkey ret", 4)
    for touche in frappes:
        moniteur("sendkey " + touche)
    time.sleep(2); moniteur("quit"); q.wait()
    return open(serie, "rb").read().replace(b"\r", b"")


bon = b"\nok" in demarre("1", ["e", "c", "h", "o", "spc", "o", "k", "ret"])
print("OK   " if bon else "ECHEC", "clavier apres le menu")
# AZERTY : la touche "m" de ce clavier est a la place du point-virgule ; on demande le nom du shell
psh = demarre("4", ["p", "s", "ret"])
vu = b"psh" in psh
print("OK   " if vu else "ECHEC", "l'entree 4 ouvre le shell psh")
if not vu:
    print(psh[-600:])
bon = bon and vu
sh = demarre("5", ["e", "c", "h", "o", "spc", "o", "k", "ret"])
vu = b"\nok" in sh and b"OSX:/# " in sh
print("OK   " if vu else "ECHEC", "l'entree 5 ouvre le shell sh")
bon = bon and vu
sys.exit(0 if bon else 1)
