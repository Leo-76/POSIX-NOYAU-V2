# Commandes et tâches différées

## Autres commandes

- à la manière d'UNIX V7 : `banner`, `rev`, `col`, `cb`, `look`, `lorder`, `ptx`, `deroff`, `roff`, `nroff`, `typo`,
  `diff3`, `egrep`, `fgrep`, `factor`, `primes`, `sum`, `size`, `units`, `dc`, `bas`, `cc`, `wall`, `write`, `who`,
  `mail`, `quot`, `calendar`, `tar`, `crypt`, `graph`, `plot`, `spline`
- développement : `c17`, `as`, `ld`, `make`, `lex`, `yacc`, `awk`, `m4`, `patch`, `ar`, `nm`, `strip`
- réseau : `ifconfig`, `dhclient`, `nc`, `ping`
- comptabilité et état : `accton`, `sa`, `ac`, `last`, `pstat`, `iostat`
- mise au point : `adb` (points d'arrêt, pas à pas, sans désassembleur), `prof`, `lint`
- documents : `spell`, `tbl`, `eqn`, `troff` (PostScript), `refer`, avec `nroff` et `deroff`
- liaisons et leçons : `cu` (second port série), `uucp` et `uucpd`, `learn`
- Fortran : `f77` (un sous-ensemble de Fortran 77, par `as` et `ld`) et `ratfor`
- disques : `mkfs`, `mount`, `umount`, `mknod`, `icheck`, `dcheck`, `ncheck`, `clri`, `dump`, `restor`
- jeux : `jeux` en donne la liste (`chess`, `checkers`, `backgammon`, `reversi`, `grotte`...)
- messagerie et sources : `mailx`, et SCCS (`admin`, `get`, `delta`, `unget`, `sact`, `prs`, `rmdel`, `val`, `sccs`)
- à la manière de GNU (`gnu/`) : `tac`, `shuf`, `stat`, `nproc`, `md5sum`, `sha1sum`, `truncate`
- à la manière de Darwin (`xnu/`) : `sw_vers`, `sysctl`, `vm_stat`, `zprint`, `cpustat`
- à la manière de BSD (`bsd/`) : `jot`, `lam`, `rs`, `printenv`, `whoami`, `mktemp`, `hostname`, `groups`, `uptime`,
  `column`, `hexdump`, `dmesg`, `pgrep`, `pkill`, `killall`, `getopt`, `uuidgen`, `kenv`, `whereis`, `colrm`, `fsync`
- à la manière de BSD, processus et machine : `pwait`, `domainname`, `top`, `users`, `daemon`, `service`, `lockf`,
  `script`, `reboot`, `shutdown`, `chroot`, `fsck`
- à la manière de BSD, textes et fichiers : `less`, `cpio`, `gzip` (et `gunzip`), `number`, `caesar`, `pom`
- à la manière de BSD, administration : `adduser`, `vipw`, `nologin`, `syslogd`, `zdump` (sans heure d'été)
- textes et outils : `test` et `[` externes, `fmt`, `install`, `sdiff`, `unifdef`, `vis`, `unvis`, `soelim`,
  `ident`, `shar`, `getent`, `apply`
- système et administration : `w`, `vmstat`, `lastcomm`, `limits`, `locate`, `leave`, `ministat`, `pciconf`,
  `mtree`, `sysrc`, `periodic`, `newsyslog`, `rcorder` ; réglages dans `/etc/rc.conf`
- calendrier et réseau : `ncal` (libcalendar), `fetch` (libfetch, HTTP sans TLS), `whois`
- tables de reference : `/usr/share/misc/ascii` et `/usr/share/misc/operator`

## Tâches différées

Un démon `cron`, lancé par init, exécute les travaux de `at`, `batch` et `crontab`. La sortie des travaux n'est pas envoyée par `mail` : elle est ajoutée à `/var/mail/<utilisateur>`. `batch` lance au plus tôt (la charge n'est pas
mesurée) ; `/etc/at.allow` ou `at.deny` (et `cron.allow` ou `cron.deny` pour `crontab`) disent qui peut s'en servir ; sans aucun des deux, root seul.
