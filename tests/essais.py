#!/usr/bin/env python3
"""Demarre le noyau sous QEMU, parle au terminal par la liaison serie, puis eteint.
Usage : python3 tests/essais.py [--iso build/posix-noyau.iso]"""
import os, re, select, subprocess, sys, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
base = ["qemu-system-x86_64", "-m", "128", "-display", "none", "-serial", "stdio", "-monitor", "none", "-no-reboot"]
if "--iso" in sys.argv:
    cmd = base + ["-cdrom", sys.argv[sys.argv.index("--iso") + 1], "-boot", "d"]
else:
    cmd = base + ["-kernel", os.path.join(racine, "build/noyau.elf")]
q = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
journal = b""
pos = 0
resultats = []


def attend(motif, delai=30):
    """Attend motif apres la derniere position lue ; renvoie le texte recu entre les deux."""
    global journal, pos
    fin = time.time() + delai
    while True:
        texte = journal.replace(b"\r", b"")
        m = re.compile(motif.encode()).search(texte, pos)
        if m:
            morceau = texte[pos:m.end()].decode(errors="replace")
            pos = m.end()
            return morceau
        if time.time() > fin:
            return None
        if select.select([q.stdout], [], [], 0.2)[0]:
            d = os.read(q.stdout.fileno(), 4096)
            if not d:
                return None
            journal += d


def tape(s, pause=0.15):
    time.sleep(pause)
    q.stdin.write(s.encode() if isinstance(s, str) else s)
    q.stdin.flush()


def verifie(nom, envoi, motif, delai=20, pause=0.15):
    if envoi is not None:
        tape(envoi, pause)
    r = attend(motif, delai)
    resultats.append((nom, r is not None))
    return r or ""


INVITE = r"\n?OSX:[/\w]*[#$] "
try:
    verifie("demarrage jusqu'au shell", None, r"/# ", 60)
    serie = verifie("la serie d'essais se termine", "essais\n", r"BILAN \d+/\d+\n", 120)
    for ligne in serie.splitlines():
        m = re.match(r"(OK   |ECHEC) (.*)", ligne)
        if m:
            resultats.append((m.group(2), m.group(1) == "OK   "))
    attend(INVITE)
    verifie("terminal : tube interactif", "echo salut | cat\n", r"\nsalut\nOSX:/# ")
    verifie("terminal : retour arriere", "echo abX\x7fc\n", r"\nabc\nOSX:/# ")
    verifie("terminal : Ctrl-U efface la ligne", "nimporte\x15echo ok\n", r"\nok\nOSX:/# ")
    verifie("terminal : Ctrl-D termine cat", "cat\n", r"cat\n")
    verifie("terminal : cat repete la ligne", "ligne\n", r"ligne\nligne\n")
    verifie("terminal : ... puis fin de fichier", "\x04", r"/# ")
    verifie("terminal : statut 0 apres Ctrl-D", "echo $?\n", r"\n0\nOSX:/# ")
    tape("sleep 30\n")
    attend(r"sleep 30\n")
    verifie("travaux : Ctrl-C interrompt sleep", "\x03", r"/# ", 5, 0.5)
    verifie("travaux : statut 130", "echo $?\n", r"\n130\nOSX:/# ")
    tape("cat\n")
    attend(r"cat\n")
    verifie("travaux : Ctrl-Z suspend cat", "\x1a", r"suspendu +cat", 5, 0.5)
    attend(INVITE)
    verifie("travaux : jobs le liste", "jobs\n", r"\[1\] suspendu +cat\nOSX:/# ")
    tape("fg\n")
    attend(r"fg\ncat\n")
    verifie("travaux : fg le reprend", "repris\n", r"repris\nrepris\n")
    tape("\x04")
    attend(INVITE)
    verifie("travaux : & puis wait", "sleep 1 &\n", r"\[1\] \d+\nOSX:/# ")
    verifie("travaux : wait attend la fin", "wait; echo apres\n", r"apres\nOSX:/# ")
    verifie("travaux : lecture en arriere-plan suspendue", "cat &\n", r"/# ")
    verifie("travaux : ... SIGTTIN signale", "sleep 1; jobs\n", r"suspendu +cat", 10)
    attend(INVITE)
    tape("fg\n")
    attend(r"fg\ncat\n")
    tape("\x04", 0.4)
    attend(INVITE)
    tape("cat\n")
    attend(r"cat\n")
    verifie("terminal : Ctrl-\\ envoie SIGQUIT", "\x1c", r"/# ", 5, 0.5)
    verifie("terminal : statut 131", "echo $?\n", r"\n131\nOSX:/# ")
    verifie("shell : variables et jokers", "D=/etc; echo $D/m*d '$D'\n", r"\n/etc/motd \$D\nOSX:/etc# |\n/etc/motd \$D\nOSX:/# ")
    verifie("noyau : pidfd, splice et affinite", "essai_noyau2\n", r"essai_noyau2 : (\d+)/\1\b", 30)
    verifie("shell : 2> et commande inconnue", "nexiste 2> /tmp/err; echo $?; cat /tmp/err\n", r"127\nnexiste: commande introuvable\nOSX:/# ")
    verifie("shell : Ctrl-D puis init relance un shell", "\x04", r"\[init\] shell termine \(127\), relance\n.*/# |\[init\] shell termine \(0\), relance\n(.|\n)*/# ")
    tape("arret\n")
    try:
        q.wait(10)
    except subprocess.TimeoutExpired:
        pass
    resultats.append(("arret : QEMU s'eteint", q.poll() is not None))
finally:
    if q.poll() is None:
        q.kill()

texte = journal.replace(b"\r", b"").decode(errors="replace")
bilan = "".join(("OK    " if ok else "ECHEC ") + nom + "\n" for nom, ok in resultats)
bons = sum(ok for _, ok in resultats)
bilan += f"TOTAL {bons}/{len(resultats)}\n"
os.makedirs(os.path.join(racine, "build"), exist_ok=True)
open(os.path.join(racine, "build/journal.txt"), "w").write(texte + "\n" + bilan)
if bons != len(resultats) or "-v" in sys.argv:
    print(texte)
print(bilan, end="")
sys.exit(0 if bons == len(resultats) else 1)
