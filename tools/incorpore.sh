#!/bin/sh
# Ecrit sur la sortie standard l'assembleur qui incorpore au noyau les programmes et les fichiers.
# usage : incorpore.sh racine build "programmes" fichier...
top=$1; b=$2; progs=$3; shift 3
echo '.section .rodata'
# un programme : "nom" (pris dans build/bin, installe dans /bin) ou "/chemin=fichier"
n=0
for p in $progs; do
    n=$((n+1))
    case $p in
    /*=*) nom=${p%%=*}; f=${p#*=};;
    *) nom=$p; f=$b/bin/$p;;
    esac
    printf '.balign 16\nd_%s: .incbin "%s"\nf_%s:\nn_%s: .asciz "%s"\n' $n "$f" $n $n "$nom"
done
printf '.balign 8\n.global binaires\nbinaires:\n'
i=0; while [ $i -lt $n ]; do i=$((i+1)); echo ".quad n_$i, d_$i, f_$i"; done
i=0; for f in "$@"; do i=$((i+1)); echo ".quad nf$i, df$i, ff$i"; done
echo '.quad 0, 0, 0'
i=0
for f in "$@"; do
    i=$((i+1))
    case $f in
    "$top"/etc/*) d=/etc/${f#"$top"/etc/};;
    "$top"/include/*) d=/usr/include/${f#"$top"/include/};;
    "$top"/share/man/*|"$top"/???/share/man/*|"$top"/hybride/share/man/*) d=/usr/share/man/${f##*/share/man/};;
    "$top"/tests/c17/*) d=/usr/share/c17/${f#"$top"/tests/c17/};;
    "$top"/tests/devt/*) d=/usr/share/devt/${f#"$top"/tests/devt/};;
    "$top"/exemples/*) d=/usr/share/exemples/${f#"$top"/exemples/};;
    *.a|*/f77.o) d=/usr/lib/${f##*/};;
    "$b"/share/*) d=/usr/share/${f#"$b"/share/};;
    *) d=/usr/lib/c17.o;;
    esac
    printf '.balign 16\ndf%s: .incbin "%s"\nff%s:\nnf%s: .asciz "%s"\n' $i "$f" $i $i "$d"
done
