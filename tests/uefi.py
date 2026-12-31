#!/usr/bin/env python3
# Demarre l'ISO avec un micrologiciel UEFI (OVMF / edk2 de QEMU), tape par la liaison serie et
# verifie que l'ecran graphique n'est pas vide. Essaye dans QEMU seulement.
import os, select, shutil, socket, subprocess, sys, tempfile, time

def trouve(*noms):
    for n in noms:
        for d in ("/usr/local/share/qemu", "/opt/homebrew/share/qemu", "/usr/share/qemu", "/usr/share/OVMF"):
            p = os.path.join(d, n)
            if os.path.exists(p): return p
    sys.exit("micrologiciel UEFI introuvable : " + noms[0])

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
d = tempfile.mkdtemp()
code = trouve("edk2-x86_64-code.fd", "OVMF_CODE_4M.fd", "OVMF_CODE.fd")
variables = d + "/vars.fd"
shutil.copy(trouve("edk2-i386-vars.fd", "OVMF_VARS_4M.fd", "OVMF_VARS.fd"), variables)
q = subprocess.Popen(["qemu-system-x86_64", "-m", "256",
    "-drive", "if=pflash,format=raw,readonly=on,file=" + code, "-drive", "if=pflash,format=raw,file=" + variables,
    "-cdrom", os.path.join(racine, "build/posix-noyau.iso"), "-display", "none", "-serial", "stdio",
    "-monitor", "unix:" + d + "/mon,server,nowait", "-no-reboot"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
recu = b""

def attend(motif, delai):
    global recu
    fin = time.time() + delai
    while motif not in recu and time.time() < fin:
        if select.select([q.stdout], [], [], 0.5)[0]:
            b = os.read(q.stdout.fileno(), 65536)
            if not b: break
            recu += b
    return motif in recu

resultats = []
try:
    resultats.append(("demarrage jusqu'au shell", attend(b"OSX:/#", 120)))
    for c in b"echo ue''fi-$((6*7))\r":
        q.stdin.write(bytes([c])); q.stdin.flush(); time.sleep(0.05)
    resultats.append(("commande par la liaison serie", attend(b"uefi-42", 30)))
    s = socket.socket(socket.AF_UNIX); s.connect(d + "/mon"); s.sendall(f"screendump {d}/e.ppm\n".encode()); time.sleep(3); s.close()
    image = open(d + "/e.ppm", "rb").read().split(b"\n", 3)[3]
    gris = image.count(b"\xaa\xaa\xaa")
    resultats.append(("texte dessine a l'ecran", gris > 500))
finally:
    q.kill()
    shutil.rmtree(d, ignore_errors=True)
for nom, ok in resultats: print("OK   " if ok else "ECHEC", nom)
n = sum(ok for _, ok in resultats)
print(f"uefi : {n}/3")
sys.exit(n != 3)
