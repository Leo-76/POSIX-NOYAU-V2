#!/usr/bin/env python3
"""Essais aux limites de NOYAU-BSD : disque plein, trop de processus, coupure brutale, commandes
demesurees, connexions en nombre. Usage : python3 tests/limites.py [build]"""
import os, re, socket, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verifie as banc
from verifie import Machine, cmd, verifie, disque, port_libre

def vivant(m):
    return "\ntoujours-la\n" in cmd(m, "echo toujours-la") and "PANIQUE" not in m.tout

def disque_plein():
    print("disque plein")
    d = disque()
    m = Machine(d)
    try:
        m.attend("essai$ ")
        cmd(m, "echo temoin-intact > /etc/temoin")
        cmd(m, "echo " + "a" * 63 + " > /s0")
        for i in range(6):
            cmd(m, "cat /s%d /s%d /s%d /s%d > /s%d" % (i, i, i, i, i + 1), delai=60)
        verifie("fichier de 256 Kio", re.search(r"262144\s+s6\n", cmd(m, "ls /")) is not None)
        cmd(m, "cat /s6 /etc/temoin > /trop", delai=60)
        verifie("au-dela de 256 Kio : refuse, pas de panique", vivant(m))
        plein = False
        for i in range(30):
            if "illisible" in cmd(m, "cat /s6 > /r%d" % i, delai=60):
                plein = True
                break
        verifie("le disque finit par etre plein", plein)
        for i in range(5, -1, -1):          # boucher les trous restants
            for j in range(4):
                if "illisible" in cmd(m, "cat /s%d > /q%d%d" % (i, i, j), delai=60):
                    break
        for j in range(40):
            cmd(m, "echo " + "b" * 60 + " > /etc/bouche%d" % j)
        cmd(m, "cat /s3 >> /etc/temoin", delai=60)
        verifie("ajout refuse sans perdre le fichier", "temoin-intact" in cmd(m, "cat /etc/temoin"))
        for j in range(60):
            cmd(m, "echo x > /etc/nom%d" % j)
        r = cmd(m, "ls /etc", delai=60)
        verifie("le repertoire garde son contenu", " temoin\n" in r and " motd\n" in r)
        r = cmd(m, "ls /")
        verifie("la racine garde son contenu", " s6\n" in r and " etc/\n" in r)
        r = cmd(m, "rm /r0")
        verifie("suppression possible disque plein", "echec" not in r and " r0\n" not in cmd(m, "ls /"))
        cmd(m, "echo apres-menage > /tmp/x ; cat /s3 > /neuf", delai=60)
        verifie("la place rendue resert", re.search(r"4096\s+neuf\n", cmd(m, "ls /")) is not None)
        verifie("noyau vivant apres disque plein", vivant(m))
    finally:
        m.arrete()

def processus():
    print("trop de processus")
    m = Machine(disque())
    try:
        m.attend("essai$ ")
        for _ in range(40):
            cmd(m, "sleep 20 &")
        verifie("table pleine : noyau vivant", "PANIQUE" not in m.tout)
        time.sleep(21)
        cmd(m, "")
        verifie("les processus finis liberent leur place", vivant(m))
        avant = None
        for i in range(3):
            for _ in range(40):
                cmd(m, "echo a | cat | wc")
            p = int(re.search(r"pages libres (\d+)", cmd(m, "etat")).group(1))
            avant = avant if avant is not None else p
        verifie("pas de fuite de memoire sur 80 tubes de plus", avant - p <= 8)
        r = cmd(m, "echo long" + " | cat" * 9)
        verifie("tube de dix commandes : resultat ou refus explicite", "\nlong\n" in r or "trop de commandes" in r)
        cmd(m, "echo " + "m " * 200)
        verifie("ligne de 400 caracteres", vivant(m))
        m.envoie("x" * 2000 + "\n")
        m.attend("essai$ ")
        verifie("ligne de 2000 caracteres", vivant(m))
    finally:
        m.arrete()

def coupure():
    print("coupure brutale")
    d = disque()
    m = Machine(d)
    try:
        m.attend("essai$ ")
        cmd(m, "echo garde > /etc/garde ; sync")
        cmd(m, "echo pas-encore-ecrit > /etc/volatil")
    finally:
        m.arrete()                      # QEMU tue : aucune ecriture de plus
    m = Machine(d)
    try:
        verifie("redemarre apres coupure", m.attend("essai$ ") is not None and "PANIQUE" not in m.tout)
        verifie("ce qui a ete synchronise est relu", "\ngarde\n" in cmd(m, "cat /etc/garde"))
    finally:
        m.arrete()

def connexions():
    print("connexions en nombre")
    pe = port_libre()
    net = ("-netdev", "user,id=n,hostfwd=tcp:127.0.0.1:%d-:7" % pe, "-device", "e1000,netdev=n,romfile=")
    m = Machine(disque() + net)
    def echo(msg):
        try:
            c = socket.create_connection(("127.0.0.1", pe), timeout=8)
            c.sendall(msg)
            r = c.recv(100)
            c.close()
            return r == msg
        except OSError:
            return False
    try:
        m.attend("essai$ ")
        ouvertes = [socket.create_connection(("127.0.0.1", pe), timeout=8) for _ in range(60)]
        time.sleep(2)
        verifie("60 connexions ouvertes : noyau vivant", vivant(m))
        for c in ouvertes:
            c.close()
        time.sleep(3)
        verifie("echo apres la rafale", echo(b"apres"))
        verifie("200 connexions courtes", sum(echo(b"n%d" % i) for i in range(200)) == 200)
        verifie("ping encore la", "3/3 recus" in cmd(m, "ping 10.0.2.2"))
    finally:
        m.arrete()

if __name__ == "__main__":
    for f in (disque_plein, processus, coupure, connexions):
        try:
            f()
        except Exception as x:
            verifie("%s interrompu : %r" % (f.__name__, x), False)
    print("%d/%d" % (banc.total - len(banc.echecs), banc.total))
    sys.exit(1 if banc.echecs else 0)
