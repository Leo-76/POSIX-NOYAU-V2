#!/usr/bin/env python3
"""Demarre NOYAU-ESSAI sous QEMU, pilote la console serie et verifie les reponses."""
import subprocess, sys, os, select, time
import http.server, socket, threading, urllib.request

B = sys.argv[1] if len(sys.argv) > 1 else "build"
echecs, total = [], 0

def verifie(nom, cond):
    global total
    total += 1
    print(("  ok    " if cond else "  ECHEC ") + nom)
    if not cond:
        echecs.append(nom)

class Machine:
    def __init__(self, options=(), append=""):
        cmd = ["qemu-system-x86_64", "-m", "256", "-kernel", os.path.join(B, "noyau.elf"),
               "-append", append, "-display", "none", "-serial", "stdio", "-monitor", "none",
               "-no-reboot", "-device", "isa-debug-exit,iobase=0xf4,iosize=1", *options]
        self.p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.tout, self.pos = "", 0

    def attend(self, motif, delai=20):
        fin = time.time() + delai
        while True:
            i = self.tout.find(motif, self.pos)
            if i >= 0:
                avant, self.pos = self.tout[self.pos:i], i + len(motif)
                return avant
            r, _, _ = select.select([self.p.stdout], [], [], max(0, fin - time.time()))
            d = os.read(self.p.stdout.fileno(), 4096) if r else b""
            if not d:
                return None
            self.tout += d.decode("utf-8", "replace").replace("\r", "")

    def envoie(self, s):
        for c in s.encode():            # octet par octet : le port serie n'a qu'une petite file
            self.p.stdin.write(bytes([c])); self.p.stdin.flush(); time.sleep(0.002)

    def arrete(self):
        if self.p.poll() is None:
            self.p.kill()
        self.p.wait()

def disque():
    img = os.path.join(B, "disque.img")
    with open(img, "wb") as f:
        f.truncate(8 * 1024 * 1024)
    return ("-drive", "file=%s,format=raw,if=ide" % img)

def amorcage():
    print("amorcage, memoire, processus")
    m = Machine(disque(), "essai")
    try:
        m.attend("essais termines", 60)
        for n in ("exception", "horloge", "buddy", "tas", "demande", "copie-ecriture", "echange", "liberation", "fork-wait", "wait-sans-fils", "exec-arguments",
                  "faute-tue", "instruction-privilegiee", "pointeur-noyau-refuse", "sbrk",
                  "preemption", "nice", "sommeil", "kill",
                  "ffs-fichier", "ffs-supprime", "repertoires", "liste", "tmp-memoire", "dev-nul",
                  "tube-ouvre", "tube-mbuf", "prise-ecoute", "prise-locale", "grande-memoire"):
            verifie(n, "ESSAI %s OK" % n in m.tout)
    finally:
        m.arrete()
    return m

def cmd(m, ligne, motif="essai$ ", delai=20):
    m.envoie(ligne + "\n")
    return m.attend(motif, delai) or ""

def shell():
    print("terminal et shell")
    d = disque()
    m = Machine(d)
    try:
        verifie("invite et /etc/motd", m.attend("essai$ ") is not None and "Bienvenue" in m.tout)
        verifie("echo et effacement", "bonjour\n" in cmd(m, "echo bonjouX\x7fr"))
        verifie("ligne effacee par ^U", "\nbon\n" in cmd(m, "echo mauvais\x15echo bon"))
        r = cmd(m, "ls /bin")
        verifie("ls /bin", " sh\n" in r and " cat\n" in r)
        cmd(m, "echo un deux trois > /tmp/f ; echo quatre >> /tmp/f")
        verifie("redirections", "un deux trois\nquatre\n" in cmd(m, "cat < /tmp/f"))
        verifie("tubes", "\n2 4 21\n" in cmd(m, "cat /tmp/f | cat | wc"))
        cmd(m, "echo un contenu bien long > /tmp/v ; echo court > /tmp/v")
        verifie("> vide le fichier de /tmp", "\n1 1 6\n" in cmd(m, "cat /tmp/v | wc"))
        cmd(m, "mkdir /etc/d ; cd /etc/d ; echo persiste > g ; cd /")
        verifie("cd et chemins", "persiste" in cmd(m, "cat etc/d/g"))
        verifie("commande inconnue", "commande inconnue" in cmd(m, "rien"))
        cmd(m, "sleep 30 &")
        verifie("ps", "sleep" in cmd(m, "ps"))
        m.envoie("sleep 60\n"); time.sleep(0.5)
        m.envoie("\x03")
        verifie("^C tue la commande d'avant-plan", "(code 130)" in (m.attend("essai$ ") or ""))
        m.envoie("cat\n"); time.sleep(0.3)
        m.envoie("ligne lue\n"); m.attend("ligne lue\n")
        verifie("cat lit le terminal", m.attend("ligne lue\n") is not None)
        m.envoie("\x04")
        verifie("^D finit la lecture", m.attend("essai$ ") is not None)
        cmd(m, "arret", "arret\n")
        m.p.wait(timeout=10)
        verifie("arret de la machine", m.p.returncode is not None)
    finally:
        m.arrete()
    m = Machine(d)                     # second demarrage sur le meme disque
    try:
        m.attend("essai$ ")
        verifie("disque relu apres redemarrage", "ffs monte" in m.tout and "persiste" in cmd(m, "cat /etc/d/g"))
    finally:
        m.arrete()

def pression():
    print("les memes essais avec 40 pages utilisateur en memoire (echange sur disque)")
    m = Machine(disque(), "essai cadres=40")
    try:
        m.attend("essais termines", 180)
        utilisateur = m.tout[m.tout.find("fichiers : ffs"):]
        ok = utilisateur.count(" OK\n")
        import re
        x = re.search(r"memoire : \d+ copies, (\d+) evictions, (\d+) retours", utilisateur)
        # les essais internes du noyau, avant eux, font deja des evictions : on compare avec eux
        k = re.search(r"echange : (\d+) evictions, (\d+) retours", m.tout)
        plus = (int(x[1]) - int(k[1]), int(x[2]) - int(k[2])) if x and k else (0, 0)
        print("        evictions et retours des programmes : %d, %d" % plus)
        verifie("l'echange a servi aux programmes", plus[0] > 0 and plus[1] > 0)
        verifie("essais utilisateur sous pression (%d reussis)" % ok,
                ok == 22 and "ECHEC" not in utilisateur and "PANIQUE" not in m.tout)
    finally:
        m.arrete()

def compat():
    print("appels Linux et XNU")
    m = Machine(disque())
    try:
        m.attend("essai$ ")
        r = cmd(m, "compat", "compat : fini", 60)
        for n in ("eventfd", "eventfd-attente", "timerfd", "signalfd", "epoll", "inotify",
                  "mmap-mincore", "mremap", "madvise", "projection-lecture-seule", "munmap", "memfd-copy_file_range",
                  "flock", "xattr", "prctl-nom", "prctl-mort-du-pere", "sockets-multiples", "sysinfo",
                  "host_info", "horloges", "semaphores", "mach_msg", "inventaire", "task_info", "mib", "getrandom", "kqueue"):
            verifie(n, "ESSAI %s OK" % n in r)
        verifie("aucune panique", "PANIQUE" not in m.tout)
    finally:
        m.arrete()

def port_libre(genre=socket.SOCK_STREAM):
    s = socket.socket(socket.AF_INET, genre)
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p

def reseau():
    print("reseau (e1000, reseau \"user\" de QEMU)")
    class Page(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            self.send_response(200); self.end_headers()
            self.wfile.write(b"page de l'hote " + self.path.encode() + b"\n" + b"x" * 30000 + b"\nFIN-HOTE\n")
        def log_message(self, *a):
            pass
    serveur = http.server.HTTPServer(("127.0.0.1", 0), Page)
    threading.Thread(target=serveur.serve_forever, daemon=True).start()
    pe, ph, pu = port_libre(), port_libre(), port_libre(socket.SOCK_DGRAM)
    net = ("-netdev", "user,id=n,hostfwd=tcp:127.0.0.1:%d-:7,hostfwd=tcp:127.0.0.1:%d-:80,"
           "hostfwd=udp:127.0.0.1:%d-:7" % (pe, ph, pu), "-device", "e1000,netdev=n,romfile=")
    m = Machine(disque() + net)
    try:
        verifie("carte trouvee", m.attend("essai$ ") is not None and "reseau : e1000" in m.tout)
        verifie("ping passerelle", "3/3 recus" in cmd(m, "ping 10.0.2.2"))
        r = cmd(m, "http 10.0.2.2 %d /essai" % serveur.server_port, delai=30)
        verifie("client TCP vers l'hote (30 000 octets)", "page de l'hote /essai" in r and "FIN-HOTE" in r and r.count("x") >= 30000)
        verifie("connexion refusee", "refusee" in cmd(m, "http 10.0.2.2 %d" % port_libre(), delai=30))

        u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); u.settimeout(3)
        u.sendto(b"datagramme", ("127.0.0.1", pu))
        try:
            recu = u.recv(100)
        except OSError:
            recu = b""
        verifie("echo UDP depuis l'hote", recu == b"datagramme")
        u.close()

        envoi = os.urandom(200000)
        c = socket.create_connection(("127.0.0.1", pe), timeout=20)
        t = threading.Thread(target=c.sendall, args=(envoi,), daemon=True); t.start()
        recu = b""
        try:
            while len(recu) < len(envoi):
                d = c.recv(65536)
                if not d:
                    break
                recu += d
        except OSError:
            pass
        c.close()
        verifie("echo TCP depuis l'hote (200 000 octets)", recu == envoi)

        try:
            page = urllib.request.urlopen("http://127.0.0.1:%d/" % ph, timeout=10).read()
        except OSError:
            page = b""
        verifie("serveur HTTP (fichier du ffs)", b"systeme de fichiers de NOYAU-ESSAI" in page)
    finally:
        m.arrete()
        serveur.shutdown()

if __name__ == "__main__":
    amorcage()
    shell()
    compat()
    reseau()
    pression()
    print("%d/%d" % (total - len(echecs), total))
    sys.exit(1 if echecs else 0)
