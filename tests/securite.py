#!/usr/bin/env python3
"""passwd, su, login et chiffre dans le noyau sous QEMU : sur le processeur par defaut, sans RDRAND (alea de
repli), ou avec --max (-cpu max, RDRAND)."""
import os, select, subprocess, sys, time
racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
maxi = "--max" in sys.argv
if maxi:
    sys.argv.remove("--max")
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]
q = subprocess.Popen(["qemu-system-x86_64", *(["-cpu", "max"] if maxi else []), *cible, "-nographic", "-no-reboot", "-m", "128"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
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


def essai(nom, envoi, motif, delai=30):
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


lit(30, b"OSX:/# ")
res = [] if maxi else [
    essai("au demarrage, pas assez d'alea : passwd refuse", b"passwd\n", b"pas encore assez d'alea"),
    essai("... rien n'est change", b"grep -c '^root:\\*' /etc/shadow\n", b"\n1"),
    essai("quelques lignes tapees", b"echo une ligne pour faire du bruit ; echo et une autre encore ; echo fin-$((1+1))\n", b"\nfin-2"),
]
res += [
    essai("passwd root", b"passwd\n", b"Nouveau mot de passe : "),
    essai("... saisie", b"racine-1\n", b"Encore : "),
    essai("... enregistre", b"racine-1\n", b"OSX:/# "),
    essai("l'empreinte est salee et derivee", b"grep -c '^root:\\$p\\$20000\\$' /etc/shadow\n", b"\n1"),
    essai("le mot de passe n'y est pas", b"grep -c racine /etc/shadow\n", b"\n0"),
    essai("su depuis invite demande le mot de passe", b"su 1000\n", b"$ "),
    essai("... invite", b"su -c 'id -u' root\n", b"Mot de passe : "),
    essai("... juste : root", b"racine-1\n", b"\n0"),
    essai("... saisie non affichee", b"su -c 'echo u=$((1+1))' root\n", b"Mot de passe : "),
    essai("... faux : refuse", b"mauvais\n", b"su: refuse"),
    essai("invite ne change pas le mot de passe de root", b"passwd root\n", b"seul root"),
    essai("retour a root", b"exit\n", b"OSX:/# "),
    essai("passwd invite par root", b"passwd invite\n", b"Nouveau mot de passe : "),
    essai("... saisie", b"invite-22\n", b"Encore : "),
    essai("... enregistre", b"invite-22\n", b"OSX:/# "),
    essai("login invite", b"login invite\n", b"Mot de passe : "),
    essai("... session", b"invite-22\n", b"$ "),
    essai("... sous son identite", b"echo $LOGNAME-$(id -u)-$(pwd)\n", b"\ninvite-1000-/home/invite"),
    essai("... fin", b"exit\n", b"OSX:/# "),
    essai("chiffre -c", b"echo tres-secret > /tmp/s; echo phrase > /tmp/p; chiffre -c -p /tmp/p /tmp/s /tmp/c; echo r-$?\n", b"\nr-0"),
    essai("... le clair n'y est pas", b"grep -c tres-secret /tmp/c\n", b"\n0"),
    essai("chiffre -d rend le clair", b"chiffre -d -p /tmp/p /tmp/c /tmp/d; cat /tmp/d\n", b"\ntres-secret"),
    essai("mauvaise phrase refusee", b"echo autre > /tmp/f; chiffre -d -p /tmp/f /tmp/c /tmp/e; echo r-$?; ls /tmp/e\n", b"\nr-1"),
    essai("fichier modifie refuse", b"cp /tmp/c /tmp/g; echo x >> /tmp/g; chiffre -d -p /tmp/p /tmp/g /tmp/h; echo r-$?\n", b"\nr-1"),
    essai("sortie existante non ecrasee", b"chiffre -d -p /tmp/p /tmp/c /tmp/d; echo r-$?\n", b"\nr-1"),
]
q.kill()
print("securite : %d/%d" % (sum(res), len(res)))
sys.exit(0 if all(res) else 1)
