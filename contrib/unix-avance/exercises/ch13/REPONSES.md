# Chapitre 13

**13.1** Après `chroot`, `/dev/log` n'existe pas dans la nouvelle racine : les messages se perdent. Appeler `openlog` avec `LOG_NDELAY` avant `chroot`, ou fournir la socket dans la nouvelle racine.

**13.2** `rsyslogd` s'est mis en arrière-plan avec un second `fork` : il n'est pas chef de session, pour ne jamais acquérir de terminal.

**13.3** La liste dépend de la machine : `ps -eo pid,ppid,sid,tty,user,comm | awk '$4=="?"'`, puis `man` ou `systemctl status PID` pour le rôle de chacun.

**13.4** Sans terminal de contrôle, `getlogin` peut échouer (ou, sous Linux, répondre d'après le `loginuid` de la session d'origine). Programme `ex13_4 /chemin/absolu`.
