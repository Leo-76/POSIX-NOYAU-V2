#!/usr/bin/env python3
"""Essais du langage du shell et de l'edition de ligne, dans le noyau sous QEMU."""
import os, select, subprocess, sys, time
racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]
q = subprocess.Popen(["qemu-system-x86_64", *cible, "-nographic", "-no-reboot", "-m", "128"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
j = b""

def lit(delai, motif=None):
    global j
    fin = time.time() + delai
    while time.time() < fin:
        if select.select([q.stdout], [], [], 0.05)[0]:
            j += os.read(q.stdout.fileno(), 4096)
        if motif and motif in j:
            return True
    return False

def tape(s, pause=0.003):
    for c in s:
        q.stdin.write(bytes([c])); q.stdin.flush(); time.sleep(pause)

def essai(nom, envoi, motif, delai=8):
    global j
    j = b""
    tape(envoi)
    ok = lit(delai, motif)
    print("OK   " if ok else "ECHEC", nom)
    lit(0.3)
    return ok

lit(20, b"OSX:/# ")
tape(b"cat > /tmp/t.sh <<'FINTEST'\n")
for ligne in open(os.path.join(racine, "tests/shell.sh"), "rb").read().split(b"\n"):
    tape(ligne + b"\n"); lit(0.15)
tape(b"FINTEST\n"); lit(2); j = b""
tape(b"sh /tmp/t.sh\n"); lit(300, b"shell : "); lit(1)
texte = j.decode(errors="replace").replace("\r", "")
print("\n".join(l for l in texte.split("\n") if "ECHEC" in l or "shell :" in l or "sh:" in l))
bon = "shell : 724/724" in texte
res = [
    essai("fleche haut : rappelle la ligne", b"echo un-$((1+1))\n", b"\nun-2"),
    essai("... et l'execute", b"\x1b[A\n", b"\nun-2"),
    essai("fleche gauche : insertion", b"echo ac\x1b[Db\n", b"\nabc"),
    essai("Ctrl-U et Ctrl-A", b"xxx\x15ho z9\x01\x01ec\n", b"\nz9"),
    essai("Tab complete un fichier", b"cat /etc/pass\t\n", b"root:"),
    essai("Tab complete une commande", b"unam\t\n", b"\nPOSIX"),
    essai("commande sur plusieurs lignes", b"for i in 1 2\ndo echo n$i\ndone\n", b"\nn2"),
    essai("Ctrl-C abandonne la ligne", b"echo abc\x03", b"OSX:/# "),
    essai("history", b"history\n", b"echo un-$((1+1))"),
    essai("... (marque pour la recherche)", b"echo trouve-$((40+2))\n", b"\ntrouve-42"),
    essai("... (autre commande)", b"true\n", b"OSX:/# "),
    essai("Ctrl-R retrouve et execute", b"\x12trouve\n", b"\ntrouve-42"),
]
q.kill()
print("edition : %d/%d" % (sum(res), len(res)))
sys.exit(0 if bon and all(res) else 1)
