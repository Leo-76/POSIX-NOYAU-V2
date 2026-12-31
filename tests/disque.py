#!/usr/bin/env python3
"""Disque persistant : ecrit, redemarre, relit. Verifie aussi qu'un disque inconnu reste intact.
Usage : python3 tests/disque.py [--iso build/posix-noyau.iso]"""
import os, select, subprocess, sys, tempfile, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cible = ["-cdrom", sys.argv[2], "-boot", "d"] if sys.argv[1:2] == ["--iso"] else ["-kernel", os.path.join(racine, "build/noyau.elf")]


def branche(disque, genre):
    """Les options QEMU du disque : maitre IDE, disque SATA sur un controleur AHCI, ou NVMe."""
    if genre == "NVMe":
        return ["-drive", f"id=d0,if=none,format=raw,file={disque}", "-device", "nvme,serial=essai,drive=d0"]
    if genre == "IDE":
        return ["-drive", f"file={disque},format=raw,if=ide"]
    return ["-device", "ahci,id=ahci", "-drive", f"id=d0,if=none,format=raw,file={disque}", "-device", "ide-hd,drive=d0,bus=ahci.0"]


def session(disque, commandes, genre):
    """Demarre avec le disque, tape chaque commande, renvoie toute la sortie."""
    q = subprocess.Popen(["qemu-system-x86_64", "-m", "128", *cible, "-nographic", "-no-reboot",
                          *branche(disque, genre)], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    j = b""

    def jusqu_a(motif, depuis, delai=60):
        nonlocal j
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

    try:
        jusqu_a(b"OSX:/# ", 0)
        for c in commandes:
            n = len(j)
            q.stdin.write(c.encode() + b"\n"); q.stdin.flush()
            jusqu_a(b"# ", n + len(c))
        q.stdin.write(b"arret\n"); q.stdin.flush()
        q.wait(20)
    finally:
        if q.poll() is None:
            q.kill()
    return j.decode(errors="replace").replace("\r", "")


res = []
def verifie(nom, ok):
    res.append(ok)
    print("OK   " if ok else "ECHEC", nom)


for genre in ("IDE", "SATA", "NVMe"):
  print("disque", genre)
  with tempfile.TemporaryDirectory() as d:
    img = os.path.join(d, "disque.img")
    with open(img, "wb") as f:
        f.truncate(16 << 20)
    s = session(img, ["mkdir /disque/dossier", "echo persistant-$((6*7)) > /disque/dossier/note",
                      "cp /bin/boite /disque/dossier/gros", "echo ephemere > /tmp/volatil",
                      "echo a-effacer > /disque/efface; rm /disque/efface", "cd /disque/dossier; pwd; cd /"], genre)
    verifie("disque vierge formate et monte", "disque vierge formate" in s)
    verifie("pwd dans le disque", "\n/disque/dossier\n" in s)
    s = session(img, ["cat /disque/dossier/note",
                      "cmp /bin/boite /disque/dossier/gros && echo gros-$((1+1))-ok", "ls /disque /tmp"], genre)
    verifie("le fichier survit au redemarrage", "\npersistant-42\n" in s)
    verifie("un gros fichier est relu en entier", "\ngros-2-ok\n" in s)
    ls = s.split("ls /disque /tmp", 1)[-1]
    verifie("supprime et /tmp ne reviennent pas", "efface" not in ls and "volatil" not in ls)
    s = session(img, ["mkdir -p /tmp/m 2>/dev/null || mkdir /tmp/m; echo voyage > /tmp/m/v",
                      "mv /tmp/m /disque/m; echo mv-$?; cat /disque/m/v; ls /tmp", "mv /disque/m /tmp/r; cat /tmp/r/v; ls -a /disque"], genre)
    verifie("mv entre la memoire et le disque", "\nmv-0\nvoyage\n" in s and s.count("\nvoyage\n") == 2 and "\nm\n" not in s.split("ls -a /disque", 1)[-1])
    with open(img, "r+b") as f:
        f.seek(0); f.write(b"ceci n'est pas a nous")
    avant = open(img, "rb").read()
    s = session(img, ["ls /disque"], genre)
    verifie("disque au contenu inconnu laisse intact", "contenu inconnu" in s and open(img, "rb").read() == avant)
    with open(img, "wb") as f:
        f.truncate(16 << 20); f.seek(65536); f.write(b"pas vierge")
    avant = open(img, "rb").read()
    s = session(img, ["ls /disque"], genre)
    verifie("disque ecrit plus loin que le premier bloc laisse intact", "contenu inconnu" in s and open(img, "rb").read() == avant)
print("disque : %d/%d" % (sum(res), len(res)))
sys.exit(0 if all(res) else 1)
