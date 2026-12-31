#!/usr/bin/env python3
"""Ce qui demande un terminal ou d'attendre : fc, crontab et cron, dans le noyau sous QEMU."""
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
        if motif and motif in j.replace(b"\r", b""):
            return True
    return False


def essai(nom, envoi, motif, delai=8):
    global j
    j = b""
    for c in envoi:
        q.stdin.write(bytes([c])); q.stdin.flush(); time.sleep(0.004)
    ok = lit(delai, motif)
    print("OK   " if ok else "ECHEC", nom)
    if not ok:
        print(j.decode(errors="replace"))
    lit(0.5)
    return ok


def essai_apres(commande, nom, envoi, motif):
    """Laisse la commande demarrer avant de taper : sinon la frappe arrive avant le mode canonique."""
    q.stdin.write(commande); q.stdin.flush(); time.sleep(2)
    return essai(nom, envoi, motif)


lit(20, b"OSX:/# ")
res = [
    essai("(une commande a retrouver)", b"echo un-$((1+1))\n", b"\nun-2"),
    essai("fc -s relance la derniere commande", b"fc -s\n", b"\nun-2"),
    essai("fc -s remplace", b"fc -s un=deux echo\n", b"\ndeux-2"),
    essai("fc -l liste", b"fc -l\n", b"\techo deux-$((1+1))"),
    essai("fc -e edite puis relance", b"echo avant\n", b"\navant"),
    essai("... avec ed", b"fc\n", b"\n"),
    essai("... la ligne corrigee s'execute", b"s/avant/apres/\nw\nq\n", b"\napres"),
    essai("crontab installee", b"echo '* * * * * echo cron-$LOGNAME >> /tmp/k' | crontab - ; echo pose-$?\n", b"\npose-0"),
    essai("... et d'un autre utilisateur", b"echo 'echo \"* * * * * id -u >> /tmp/u\" | crontab -' | su 1000; echo pose-$?\n", b"\npose-0"),
    essai("cron execute a la minute suivante", b"sleep 65; cat /tmp/k\n", b"\ncron-root", 90),
    essai("... sous l'identite de l'utilisateur", b"head -n 1 /tmp/u\n", b"\n1000"),
    essai("crontab -e", b"EDITOR=ed; export EDITOR; crontab -e\n", b"\n"),
    essai("... enregistre", b"$a\n5 4 * * * true\n.\nw\nq\n", b"OSX:/# "),
    essai("... relu", b"crontab -l | tail -n 1\n", b"\n5 4 * * * true"),
    essai("stty erase # et kill @", b"stty erase '#' kill '@'\n", b"# "),
    essai("# efface au prompt", b"echo abx#c-$((1+1))\n", b"\nabc-2"),
    essai("@ annule la ligne", b"faux@echo ok-$((2+2))\n", b"\nok-4"),
    essai_apres(b"cat\n", "# efface en mode canonique", b"zzq#-fin\n\x04", b"\nzz-fin"),
    essai("stty sane retablit", b"stty sane; stty -a\n", b"erase = ^?; kill = ^U"),
]
def essai_brut(nom, envoi, motif):
    """Comme essai, mais sans retirer les retours chariot."""
    global j
    j = b""
    for c in envoi:
        q.stdin.write(bytes([c])); q.stdin.flush(); time.sleep(0.004)
    fin = time.time() + 8
    while time.time() < fin and motif not in j:
        lit(0.2)
    ok = motif in j
    print("OK   " if ok else "ECHEC", nom)
    if not ok:
        print(repr(j))
    lit(0.5)
    return ok


res += [
    essai_brut("console : NL devient CR NL", b"printf 'A%s\\nB\\n' 1\n", b"A1\r\nB\r\n"),
    essai_brut("stty -onlcr : NL seul", b"stty -onlcr; printf 'A%s\\nB\\n' 2; stty onlcr\n", b"A2\nB\n"),
    essai_brut("stty ocrnl : CR devient NL", b"stty ocrnl; printf 'A%s\\rB' 3; stty -ocrnl; echo\n", b"A3\nB"),
    essai_brut("stty -opost : rien n'est change", b"stty -opost; printf 'A%s\\nB' 4; stty opost; echo\n", b"A4\nB"),
]
res += [
    essai("console getty : annonce apres la fin du shell", b"echo 'console getty' >/etc/ttys; kill -HUP 1; sleep 1; exit\n", b"\nlogin : "),
    essai("... les comptes livres restent verrouilles", b"root\n", b"Mot de passe : "),
    essai("... session refusee, getty relance", b"rien\n", b"login: refuse"),
]
q.kill()
print("systeme : %d/%d" % (sum(res), len(res)))
sys.exit(0 if all(res) else 1)
