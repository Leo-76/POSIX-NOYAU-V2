#!/usr/bin/env python3
"""Compile chaque programme de /usr/share/exemples avec c17 dans le systeme, le lance, verifie sa sortie.
Usage : python3 tests/exemples.py [--iso build/posix-noyau.iso]"""
import os, select, subprocess, sys, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]

# nom, options d'edition des liens, arguments, sortie exacte, code de retour
EXEMPLES = [
    ("arguments", "", "-v -n total 40 2", "ajoute 40\najoute 2\ntotal = 42\n", 0),
    ("fichiers", "", "", "1: un\n2: deux\n3: trois\n4: quatre\ntaille 21, droits 644\n"
                         "a la position 3 : deux\nsupprime\n", 0),
    ("processus", "", "", "fils 0 : code 10\nfils 1 : code 11\nfils 2 : code 12\nchez le pere : 100\n"
                          "message du programme echo\necho a rendu 0\n", 0),
    ("tubes", "", "", "1. abricot\n2. cerise\n3. mangue\n4. poire\nsort termine, code 0\n", 0),
    ("signaux", "", "", "SIGUSR1 recu 1 fois\nbloque : 1\ndebloque : 2\nalarme recue\nfils arrete par SIGTERM\n", 0),
    ("fils", "-lpthread", "", "somme 2002000, attendu 2002000\n", 0),
    ("tri", "", "", "Paris     2100\nLyon       520\nNantes     320\nLille      236\ntrouve Nantes au rang 2\n"
                    "1229 nombres premiers sous 10000, le dernier est 9973\n", 0),
]

q = subprocess.Popen(["qemu-system-x86_64", "-m", "128", *cible, "-nographic", "-no-reboot"],
                     stdin=subprocess.PIPE, stdout=subprocess.PIPE)
j = b""


def jusqu_a(motif, depuis, delai):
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


def lance(commande, delai=120):
    """Tape la commande ; renvoie sa sortie et son code de retour (None si elle ne finit pas)."""
    n = len(j)
    # la marque est calculee par le shell : l'echo de la ligne tapee ne la contient pas
    q.stdin.write((commande + "; echo fin$((0))=$?\n").encode()); q.stdin.flush()
    if not jusqu_a(b"OSP:/tmp# ", n + len(commande), delai):
        return j[n:].decode(errors="replace"), None
    s = j[n:].decode(errors="replace").replace("\r", "")
    s = s.split("\n", 1)[-1]                    # sans la ligne tapee
    sortie, marque, reste = s.partition("fin0=")
    return sortie, int(reste.split("\n")[0]) if marque else None


res = []


def verifie(nom, ok, detail=""):
    res.append(ok)
    print("OK   " if ok else "ECHEC", nom)
    if not ok and detail:
        print(detail)


try:
    demarre = jusqu_a(b"OSP:/# ", 0, 60)
    verifie("le systeme demarre", demarre, j.decode(errors="replace")[-2000:])
    if demarre:
        q.stdin.write(b"cd /tmp\n"); q.stdin.flush()
        jusqu_a(b"OSP:/tmp# ", 0, 30)
        for nom, liens, args, attendu, code in EXEMPLES:
            s, r = lance(f"c17 -o {nom} /usr/share/exemples/{nom}.c {liens}".rstrip(), 300)
            verifie("compile " + nom, r == 0 and s == "", f"  code {r} : {s!r}")
            s, r = lance(f"./{nom} {args}".rstrip())
            verifie("lance " + nom, r == code and s == attendu, f"  code {r} : {s!r}")
        q.stdin.write(b"arret\n"); q.stdin.flush()
        q.wait(20)
finally:
    if q.poll() is None:
        q.kill()

total = 1 + 2 * len(EXEMPLES)
print("exemples : %d/%d" % (sum(res), total))
sys.exit(0 if sum(res) == total else 1)
