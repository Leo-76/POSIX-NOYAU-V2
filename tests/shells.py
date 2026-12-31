#!/usr/bin/env python3
"""Verifie les shells sh et psh, et le programme commun boite, dans le systeme.
Usage : python3 tests/shells.py [--iso build/posix-noyau.iso]"""
import os, select, subprocess, sys, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]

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
    if not jusqu_a(b"OSX:/tmp# ", n + len(commande), delai):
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


# nom, script (sans apostrophe), sortie attendue, code de retour : le meme pour sh et psh
SCRIPTS = [
    ("boucle et calcul", "s=0; for i in 1 2 3 4; do s=$((s+i)); done; echo somme=$s", "somme=10\n", 0),
    ("while et if", "i=0; while [ $i -lt 3 ]; do i=$((i+1)); done; if [ $i -eq 3 ]; then echo trois; else echo non; fi", "trois\n", 0),
    ("case et fonction", "f() { case $1 in a*) echo debut-a;; *) echo autre;; esac; }; f abc; f xyz", "debut-a\nautre\n", 0),
    ("tube et substitution", "n=$(echo un deux trois | wc -w); echo mots=$((n))", "mots=3\n", 0),
    ("redirections", "echo ligne1 > r.txt; echo ligne2 >> r.txt; cat < r.txt", "ligne1\nligne2\n", 0),
    ("sous-shell et code", "v=dehors; (v=dedans; echo $v); echo $v; exit 7", "dedans\ndehors\n", 7),
]
BOITE = [
    ("boite echo", "boite echo bonjour", "bonjour\n", 0),
    ("boite cat", "echo contenu > c.txt; boite cat c.txt", "contenu\n", 0),
    ("boite uname", "boite uname", "POSIX-NOYAU\n", 0),
    ("boite pwd", "boite pwd", "/tmp\n", 0),
    ("boite head", "printf \"1\\n2\\n3\\n\" | boite head -n 2", "1\n2\n", 0),
    ("boite true et false", "boite true && boite false || echo faux", "faux\n", 0),
    ("boite commande inconnue", "boite rien 2>/dev/null", "", 2),
]

try:
    demarre = jusqu_a(b"OSX:/# ", 0, 60)
    verifie("le systeme demarre", demarre, j.decode(errors="replace")[-2000:])
    if demarre:
        q.stdin.write(b"cd /tmp\n"); q.stdin.flush()
        jusqu_a(b"OSX:/tmp# ", 0, 30)
        essais = [(sh + " : " + nom, "%s -c '%s'" % (sh, script), attendu, code)
                  for sh in ("sh", "psh") for nom, script, attendu, code in SCRIPTS] + BOITE
        for nom, commande, attendu, code in essais:
            s, r = lance(commande)
            verifie(nom, r == code and s == attendu, "  code %s : %r" % (r, s))
        q.stdin.write(b"arret\n"); q.stdin.flush()
        q.wait(20)
finally:
    if q.poll() is None:
        q.kill()

total = 1 + 2 * len(SCRIPTS) + len(BOITE)
print("shells : %d/%d" % (sum(res), total))
sys.exit(0 if sum(res) == total else 1)
