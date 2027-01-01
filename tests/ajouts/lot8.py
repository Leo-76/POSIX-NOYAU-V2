# lot 8 : la pile IP du noyau (ARP, IPv4, ICMP, UDP, TCP), avec des serveurs sur la machine qui construit
import socket, struct, threading

_gros = bytes(range(32, 127)) * 2000                        # 190 000 octets : plus que la file et la fenetre
_tcp = socket.socket()
_tcp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
_tcp.bind(("127.0.0.1", 0))
_tcp.listen()
_udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
_udp.bind(("127.0.0.1", 0))


def _sert_un(c):
    ordre = c.recv(64)
    if ordre.startswith(b"gros"):
        c.sendall(_gros)
    else:
        d = ordre
        while True:
            b = c.recv(65536)
            if not b:
                break
            d += b
        c.sendall(b"recu %d somme %d\n" % (len(d), sum(d)))
    c.close()


def _sert_tcp():
    while True:
        threading.Thread(target=_sert_un, args=(_tcp.accept()[0],), daemon=True).start()


def _sert_udp():
    while True:
        d, qui = _udp.recvfrom(4096)
        _udp.sendto(b"echo " + d, qui)


def _libre():
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p


for _f in (_sert_tcp, _sert_udp):
    threading.Thread(target=_f, daemon=True).start()
_pt, _pu, _entree = _tcp.getsockname()[1], _udp.getsockname()[1], _libre()
_ip = Machine(iso, ["-nic", "user,model=e1000,hostfwd=tcp:127.0.0.1:%d-:5000" % _entree])
verifie("IP : la machine demarre", _ip.demarre(60))


def _e(nom, commande, *attendus, code=0, delai=40):
    sortie, rendu = _ip.lance(commande, delai)
    verifie(nom, rendu == code and all(a in sortie for a in attendus), "%d %s" % (rendu, sortie))


_e("dhclient : adresse recue au demarrage", "ifconfig", "adresse 10.0.2.15", "passerelle 10.0.2.2")
_e("ifconfig down", "ifconfig down && ifconfig", "eth0 eteinte")
_e("dhclient : a la demande", "dhclient && ifconfig down", "adresse 10.0.2.15")
_e("IP : sans configuration, pas de route", "nc 10.0.2.2 %d" % _pt, "nc: connect", code=1)
_e("ifconfig up", "ifconfig up && ifconfig", "adresse 10.0.2.15", "passerelle 10.0.2.2")
_e("ifconfig : usage", "ifconfig abc", "usage", code=2)
_e("IP : ping avec la pile allumee", "ping -c 1 10.0.2.2", "1 recus")
_e("TCP : envoi et reponse", "echo salut | nc 10.0.2.2 %d" % _pt, "recu 6 somme %d" % sum(b"salut\n"))
_envoye = "".join("%d\n" % i for i in range(1, 20001)).encode()
_e("TCP : envoi de 100 Ko", "seq 1 20000 | nc 10.0.2.2 %d" % _pt, "recu %d somme %d" % (len(_envoye), sum(_envoye)))
_e("TCP : reception de 190 Ko", "echo gros | nc 10.0.2.2 %d >/tmp/g; wc -c </tmp/g; sum /tmp/g" % _pt, str(len(_gros)))
_s, _r = _ip.lance("tr -d ' -~' </tmp/g | wc -c", 40)
verifie("TCP : rien d'autre que les caracteres envoyes", _s.strip() == "0", _s)
_e("TCP : port ferme", "nc 10.0.2.2 %d" % _libre(), "connexion refusee", code=1)
_e("UDP : aller et retour", "echo coucou | nc -u -w 2 10.0.2.2 %d" % _pu, "echo coucou")
_e("IP : la boucle locale marche toujours", "(echo local | nc -l 5001 >/tmp/l &); sleep 1; echo | nc 127.0.0.1 5001", "local")

_ip.tape("echo depuis-le-systeme | nc -l 5000 >/tmp/r\n")
time.sleep(1.5)
_recu = b""
try:
    _c = socket.create_connection(("127.0.0.1", _entree), 10)
    _c.sendall(b"depuis-la-machine-hote\n")
    _c.shutdown(socket.SHUT_WR)
    _c.settimeout(15)
    while True:
        _b = _c.recv(4096)
        if not _b:
            break
        _recu += _b
    _c.close()
except OSError as _x:
    _recu += str(_x).encode()
verifie("TCP : connexion entrante, sens sortant", _recu == b"depuis-le-systeme\n", _recu)
time.sleep(1)
_e("TCP : connexion entrante, sens entrant", "cat /tmp/r", "depuis-la-machine-hote")
_e("ifconfig down", "ifconfig down && ifconfig", "eth0 eteinte")
_ip.arrete()

# un faux correspondant, trame par trame, qui perd le premier SYN et le premier segment de donnees
_pq, _pn = _libre(), _libre()
_fil = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
_fil.bind(("127.0.0.1", _pn))
_mac = b"\x02\x00\x00\x00\x00\x01"
_ici, _la = socket.inet_aton("10.9.0.1"), socket.inet_aton("10.9.0.2")
_vu = {"syn": 0, "donnees": 0, "texte": b"", "fin": 0}


def _somme(d):
    d += b"\0" * (len(d) & 1)
    s = sum(struct.unpack("!%dH" % (len(d) // 2), d))
    while s >> 16:
        s = (s & 0xffff) + (s >> 16)
    return ~s & 0xffff


def _correspondant():
    suite = 1000
    while True:
        t = _fil.recv(2048)
        if t[12:14] == b"\x08\x06" and t[20:22] == b"\0\x01" and t[38:42] == _ici:
            a = t[14:20] + b"\0\x02" + _mac + _ici + t[22:28] + t[28:32]
            _fil.sendto(t[6:12] + _mac + b"\x08\x06" + a + b"\0" * 18, ("127.0.0.1", _pq))
            continue
        if t[12:14] != b"\x08\x00" or t[23] != 6:
            continue
        seg = t[34:14 + struct.unpack("!H", t[16:18])[0]]
        ps, pd, seq, ack = struct.unpack("!HHII", seg[:12])
        d, f = seg[(seg[12] >> 4) * 4:], seg[13]

        def repond(drapeaux, numero, acquit):
            h = struct.pack("!HHIIBBHHH", pd, ps, numero, acquit, 5 << 4, drapeaux, 4096, 0, 0)
            h = h[:16] + struct.pack("!H", _somme(_ici + _la + struct.pack("!BBH", 0, 6, len(h)) + h)) + h[18:]
            ip = struct.pack("!BBHHHBBH", 0x45, 0, 20 + len(h), 1, 0x4000, 64, 6, 0) + _ici + _la
            ip = ip[:10] + struct.pack("!H", _somme(ip)) + ip[12:]
            _fil.sendto(t[6:12] + _mac + b"\x08\x00" + ip + h + b"\0" * 6, ("127.0.0.1", _pq))

        if f & 2:
            _vu["syn"] += 1
            if _vu["syn"] > 1:
                attendu = seq + 1
                repond(0x12, suite - 1, attendu)
            continue
        if d:
            _vu["donnees"] += 1
            if _vu["donnees"] == 1:
                continue
            if seq == attendu:
                _vu["texte"] += d
                attendu += len(d)
        if f & 1 and seq + len(d) == attendu:
            _vu["fin"] += 1
            attendu += 1
            repond(0x11, suite, attendu)
        elif d:
            repond(0x10, suite, attendu)


threading.Thread(target=_correspondant, daemon=True).start()
_ip = Machine(iso, ["-nic", "none", "-netdev", "socket,id=n,udp=127.0.0.1:%d,localaddr=127.0.0.1:%d" % (_pn, _pq),
                    "-device", "e1000,netdev=n"])
verifie("IP : seconde machine", _ip.demarre(60))
_e("TCP : avec pertes, la connexion aboutit", "ifconfig 10.9.0.2; echo perdu-puis-renvoye | nc 10.9.0.1 7", delai=60)
verifie("TCP : le SYN perdu est repete", _vu["syn"] >= 2, _vu)
verifie("TCP : les donnees perdues sont repetees", _vu["donnees"] >= 2 and _vu["texte"] == b"perdu-puis-renvoye\n", _vu)
_ip.arrete()
