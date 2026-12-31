#!/usr/bin/env python3
"""Lance la commande python (MicroPython) dans le systeme et verifie ce qu'elle affiche.
Usage : python3 tests/python.py [--iso build/posix-noyau.iso]"""
import os, select, subprocess, sys, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]
q = subprocess.Popen(["qemu-system-x86_64", "-m", "128", *cible, "-nographic", "-no-reboot"],
                     stdin=subprocess.PIPE, stdout=subprocess.PIPE)
j = b""


def attend(motif, depuis, delai=60):
    global j
    fin = time.time() + delai
    while time.time() < fin:
        if motif in j[depuis:]:
            return True
        if select.select([q.stdout], [], [], 0.1)[0]:
            d = os.read(q.stdout.fileno(), 4096)
            if not d:
                return False
            j += d
    return False


def tape(texte, motif):
    """Tape le texte, attend le motif, renvoie ce qui a ete affiche."""
    n = len(j)
    q.stdin.write(texte.encode()); q.stdin.flush()
    attend(motif.encode(), n)
    return j[n:].decode(errors="replace").replace("\r", "")


res = []


def verifie(nom, sortie, attendu):
    res.append(attendu in sortie)
    print("OK   " if res[-1] else "ECHEC", nom)
    if not res[-1]:
        print("  attendu %r, lu %r" % (attendu, sortie[-600:]))


def commande(nom, ligne, attendu):
    # la marque est calculee par le shell : l'echo de la ligne tapee ne la contient pas
    n = len(j)
    tape(ligne + "; echo fin$((0))=$?\n", "fin0=")
    attend(b"# ", j.find(b"fin0=", n), 10)    # le code de retour, puis l'invite
    s = j[n:].decode(errors="replace").replace("\r", "")
    verifie(nom, s.split("\n", 1)[-1], attendu)


try:
    assert attend(b"OSP:/# ", 0), j.decode(errors="replace")[-2000:]
    tape("cd /tmp\n", "OSP:/tmp# ")
    commande("calcul", "python -c 'print(2**100, 7/2, sum(range(101)))'",
             "1267650600228229401496703205376 3.5 5050\n")
    commande("modules", "python -c 'import math, sys, os, time; print(math.sqrt(16), sys.platform, os.getcwd())'",
             "4.0 posix-noyau /tmp\n")
    for ligne in ["def carre(n):", "    return n * n", "with open('liste.txt', 'w') as f:",
                  "    for i in range(1, 6):", "        f.write('%d %d\\n' % (i, carre(i)))",
                  "import sys", "print(open('liste.txt').read().split()[-1], sys.argv[1:])", "sys.exit(3)"]:
        tape("echo \"%s\" >> t.py\n" % ligne.replace("\\", "\\\\"), "OSP:/tmp# ")
    commande("script, fichiers et arguments", "python t.py a b", "25 ['a', 'b']\nfin0=3")
    commande("erreur", "python -c '1/0'", "ZeroDivisionError")
    commande("fichier absent", "python rien.py", "OSError")
    verifie("boucle interactive", tape("python\n", ">>> "), "MicroPython")
    verifie("ligne tapee", tape("[c.upper() for c in 'abc']\r", ">>> "), "['A', 'B', 'C']")
    verifie("fonction sur plusieurs lignes", tape("def f(x):\rreturn x+1\r\r\r\rf(41)\r", "42"), "42")
    tape("\x04", "OSP:/tmp# ")
    commande("retour au shell", "echo ici", "ici\n")
    q.stdin.write(b"arret\n"); q.stdin.flush()
    q.wait(20)
finally:
    if q.poll() is None:
        q.kill()

total = 9
print("python : %d/%d" % (sum(res), total))
sys.exit(0 if sum(res) == total else 1)
