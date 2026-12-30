# Chapitre 21

**21.1** `ipp_strerror` dans `print/ipp.h` ; `printd` journalise l'erreur.

**21.2** `print -2` (recto verso), `-l` (paysage), `-r` (portrait).

**21.3** `printd` envoie `Get-Printer-Attributes` au démarrage et n'envoie pas les options non annoncées. La réponse est cherchée en texte, sans analyse complète des attributs.

**21.4** `printq status`.

**21.5** `printq cancel ID`. La commande passe par une socket locale ; le noyau donne l'UID du demandeur. Seuls root, l'utilisateur du démon et l'utilisateur nommé dans le travail peuvent agir. Un travail en cours d'envoi ne peut pas être annulé.

**21.6** Plusieurs lignes `printer NOM HÔTE PORT`, `print -P NOM`, `printq move ID NOM`.

**21.7** Le thread d'impression relit la configuration à chaque travail (ici, sous `cfglock`) et se réveille au moins chaque seconde : inutile de le prévenir.

**21.8** `printd` décode le transfert par blocs (`chunked`).

**21.9** Écrire le numéro à largeur fixe, ou tronquer le fichier après écriture. `printd` évite le problème : il retrouve le prochain numéro à partir des travaux en file (il peut donc réutiliser des numéros après un redémarrage à file vide).
