#!/usr/bin/env python3
"""Fait parler la pile avec un autre systeme : le noyau POSIX-NOYAU-V1 sous QEMU.
Usage : python3 tests/v1.py CHEMIN/build/noyau.elf     (apres "make")"""
import os, re, select, subprocess, sys, time

if len(sys.argv) != 2:
    sys.exit(__doc__)
racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PILE, QEMU = 17001, 17002
pile = subprocess.Popen([os.path.join(racine, "pile"), "udp", str(PILE), str(QEMU), "10.9.0.2"])
q = subprocess.Popen(
    ["qemu-system-x86_64", "-m", "128", "-display", "none", "-serial", "stdio", "-monitor", "none", "-no-reboot",
     "-kernel", sys.argv[1], "-netdev",
     f"dgram,id=n,local.type=inet,local.host=127.0.0.1,local.port={QEMU},"
     f"remote.type=inet,remote.host=127.0.0.1,remote.port={PILE}", "-device", "e1000,netdev=n"],
    stdin=subprocess.PIPE, stdout=subprocess.PIPE)
journal, pos, resultats = b"", 0, []


def attend(motif, delai):
    global journal, pos
    fin = time.time() + delai
    while time.time() < fin:
        texte = journal.replace(b"\r", b"")
        m = re.compile(motif.encode()).search(texte, pos)
        if m:
            morceau, pos = texte[pos:m.end()].decode(errors="replace"), m.end()
            return morceau
        if select.select([q.stdout], [], [], 0.2)[0]:
            d = os.read(q.stdout.fileno(), 4096)
            if not d:
                break
            journal += d
    return None


def commande(c, delai=40):
    """Tape une commande et rend sa sortie, ou None si elle ne finit pas."""
    time.sleep(0.2)
    q.stdin.write((c + "; echo F''IN\n").encode())
    q.stdin.flush()
    r = attend(r"\nFIN\n", delai)
    return None if r is None else r


def verifie(nom, c, motif, delai=40):
    r = commande(c, delai)
    ok = r is not None and re.search(motif, r) is not None
    resultats.append(ok)
    print(("OK    " if ok else "ECHEC ") + nom)
    if not ok:
        print(r if r is not None else journal[-800:].decode(errors="replace"))


try:
    if attend(r"/# ", 60) is None:
        sys.exit("le noyau n'a pas demarre")
    commande("ifconfig 10.9.0.1")
    verifie("ping", "ping -c 3 -s 10.9.0.1 10.9.0.2 && echo P''ASSE", r"\nPASSE\n")
    verifie("TCP, echo d'une ligne", "echo bonjour | nc -w 5 10.9.0.2 7", r"\nbonjour\n")
    verifie("UDP, echo d'un datagramme", "echo salut | nc -u -w 2 10.9.0.2 7", r"\nsalut\n")
    verifie("TCP, page HTTP", "echo GET | nc -w 5 10.9.0.2 80", r"Bonjour de la pile\.")
    commande("echo 0123456789012345678901234567890123456789012345678901234567890 > /tmp/a")
    for _ in range(11):
        commande("cat /tmp/a /tmp/a > /tmp/b; mv /tmp/b /tmp/a")
    verifie("TCP, echo de 126976 octets", "nc -w 10 10.9.0.2 7 < /tmp/a > /tmp/r; cmp /tmp/a /tmp/r && echo P''ASSE; wc -c /tmp/a /tmp/r",
            r"\nPASSE\n", 120)
    verifie("port ferme refuse", "nc -w 5 10.9.0.2 81 < /dev/null || echo R''EFUSE", r"\nREFUSE\n")
finally:
    q.kill()
    pile.kill()
print(f"v1 : {sum(resultats)}/{len(resultats)}")
sys.exit(0 if len(resultats) == 6 and all(resultats) else 1)
