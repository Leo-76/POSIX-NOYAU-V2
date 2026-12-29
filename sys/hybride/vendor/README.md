# vendor/ : les sources officielles de Linux et de XNU

Copies sans modification, sans leur historique git. Elles ne font pas partie du noyau d'essai : rien ici
n'est compilé ni lié par son `Makefile`.

| Dossier | Origine | Version | Commit | Licence |
|---|---|---|---|---|
| `linux/` | https://github.com/torvalds/linux | v7.4 | `87b69755cfd30f028f8f8822a7f1ea88036f7d88` | GPL-2.0 avec exception appels système (`linux/COPYING`) |
| `xnu/` | https://github.com/apple-oss-distributions/xnu | xnu-12377.121.6 | `ac9718fb1af618d5ce8678d0dc6e8a58f252216f` | APSL 2.0 pour l'essentiel (`xnu/APPLE_LICENSE`), autres licences selon les fichiers |

**Licences.** La licence MIT du dépôt ne s'applique pas à ces deux dossiers. GPL-2.0 et APSL 2.0 sont
incompatibles : un binaire qui lierait du code des deux ne pourrait pas être diffusé.

## Démarrer Linux

```bash
./boot-linux.sh
```

Compile `linux/` (configuration `defconfig`) dans `../build/linux`, fabrique un initramfs avec `init.c`,
puis démarre sous QEMU. Le programme affiche la version et éteint la machine.

## XNU

XNU ne démarre pas ici. Sa compilation demande macOS avec les outils d'Apple (Xcode, SDK et Kernel Debug
Kit), et le noyau produit vise le matériel d'Apple, pas la machine `pc` de QEMU sous Linux.
