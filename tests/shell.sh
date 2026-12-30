# essais du langage du shell : chaque ligne "OK" ou "ECHEC"
n=0; e=0
v() { n=$((n+1)); if [ "$2" != "$3" ]; then e=$((e+1)); echo "ECHEC $1 : attendu <$3>, obtenu <$2>"; fi; }
v if "$(if false; then echo a; elif true; then echo b; else echo c; fi)" b
v for "$(for i in 1 2 3; do printf %s $i; done)" 123
i=0; while [ $i -lt 5 ]; do i=$((i+1)); [ $i = 2 ] && continue; [ $i = 4 ] && break; done; v while $i 4
i=0; until [ $i -ge 3 ]; do i=$((i+1)); done; v until $i 3
v case "$(case abc.c in *.h) echo h;; *.c|*.s) echo c;; *) echo x;; esac)" c
f() { local a=dedans; echo "$a $1 $#"; return 3; }
a=dehors; v fonction "$(f un deux)" "dedans un 2"; f >/dev/null; v return $? 3; v local $a dehors
v substitution "$(echo $(echo imbrique) `echo anciens`)" "imbrique anciens"
v arithmetique $((2+3*4-(6/2)%2)) 13
v affect-arith "$((x=5))$x $((1<2 && 3>=3))" "55 1"
unset u; v defaut "${u:-def}" def; v affecte "${u:=mis}$u" mismis; v plus "${u:+oui}" oui; v longueur ${#u} 3
p=/a/b/c.tar.gz; v prefixe ${p##*/} c.tar.gz; v suffixe ${p%.*} /a/b/c.tar; v long ${p%%.*} /a/b/c; v court ${p#*/} a/b/c.tar.gz
set -- "un deux" trois; v arobase "$(for x in "$@"; do printf '[%s]' "$x"; done)" "[un deux][trois]"
v etoile "$(for x in $*; do printf '[%s]' $x; done)" "[un][deux][trois]"; shift; v shift "$1 $#" "trois 1"
IFS=:; l=a:b::c; set -- $l; unset IFS; v ifs $# 4
v heredoc "$(cat <<FIN
valeur $((1+1))
FIN
)" "valeur 2"
v heredoc-cite "$(cat <<'FIN'
$HOME
FIN
)" '$HOME'
v tube-compose "$(for i in b a c; do echo $i; done | { read x; read y; echo $y$x; })" ab
printf 'un deux trois\n' > /tmp/l; read a b < /tmp/l; v read "$a|$b" "un|deux trois"
v sous-shell "$(a=1; (a=2); echo $a)" 1
v groupe "$({ echo g; echo h; } | wc -l)" 2
v non "$(! false && echo ok)" ok
v statut "$(false; echo $?)" 1
v statut-subst "$(y=$(false); echo $?)" 1
v dup "$(ls /nexiste 2>&1 >/dev/null | wc -l)" 1
v jokers "$(cd /etc; echo pass*)" passwd
v tilde "$(HOME=/tmp; echo ~/x)" /tmp/x
v eval "$(c='echo $z'; z=ev; eval $c)" ev
echo 'w=source' > /tmp/s; . /tmp/s; v point $w source
v sh-c "$(sh -c 'echo $1 $0' nom arg)" "arg nom"
v errexit "$(sh -c 'set -e; false; echo non'; echo $?)" 1
v piege "$(sh -c 'trap "echo fin" EXIT; echo corps')" "corps
fin"
v signal "$(sh -c 'trap "echo recu" USR1; kill -10 $$; echo apres')" "recu
apres"
v test "$([ -d /tmp -a ! -f /tmp ] && echo oui)" oui
v exporte "$(Q=1; export Q; sh -c 'echo $Q')" 1
sleep 0 & wait $!; v fond $? 0
v uname "$(uname)" POSIX-NOYAU; v uname-sm "$(uname -s -m)" "POSIX-NOYAU x86_64"; uname a 2>/dev/null; v uname-erreur $? 1
rm /tmp/l /tmp/s
x=abc; x=; v affectation-vide "[$x]" "[]"; eval; v eval-vide $? 0
printf 'poire\npomme\nabricot\npomme\n' > /tmp/u
v sort-uniq "$(sort /tmp/u | uniq -c | sort -rn | head -1 | tr -s ' ')" " 2 pomme"
v sort-n "$(printf '10\n9\n100\n' | sort -n | tr '\n' ' ')" "9 10 100 "
v cut "$(echo a:b:c | cut -d: -f2-)" b:c; v cut-c "$(echo abcdef | cut -c2-4)" bcd
v tr "$(echo Bonjour | tr a-z A-Z)" BONJOUR; v tr-d "$(echo a1b2 | tr -d '[:digit:]')" ab
v tail "$(tail -n 2 /tmp/u | tr '\n' ' ')" "abricot pomme "
v grep "$(grep -c '^po' /tmp/u)" 3; v grep-E "$(grep -E '^(a|z).*t$' /tmp/u)" abricot
v sed "$(echo 'un deux trois' | sed 's/\(deux\) \(trois\)/\2 \1/')" "un trois deux"
v sed-n "$(sed -n '2,3p' /tmp/u | tr '\n' ' ')" "pomme abricot "
v sed-g "$(echo aaa | sed -e 's/a/b/g' -e '$a\
fin' | tr '\n' ' ')" "bbb fin "
v expr "$(expr 2 + 3 \* 4)" 14; v expr-motif "$(expr abc123 : '[a-z]*\([0-9]*\)')" 123
v seq "$(seq 3 | tr '\n' ' ')" "1 2 3 "; v basename "$(basename /a/b.c .c) $(dirname /a/b.c)" "b /a"
mkdir /tmp/fd /tmp/fd/s; : > /tmp/fd/s/x.c; v find "$(find /tmp/fd -name '*.c')" /tmp/fd/s/x.c
v xargs "$(printf 'a b\nc\n' | xargs echo z)" "z a b c"
v tee "$(echo t | tee /tmp/te)$(cat /tmp/te)" tt
v classe "$(case 7 in [[:digit:]]) echo chiffre;; *) echo autre;; esac)" chiffre
set -- -a -b val -cd reste; OPTIND=1; o=
while getopts ab:cd k; do o="$o$k${OPTARG:-}."; done; v getopts "$o$OPTIND" "a.bval.c.d.5"
OPTIND=1; o=; while getopts :a: k -z -a; do o="$o$k=$OPTARG."; done; v getopts-erreurs "$o" "?=z.:=a."
alias dire='echo bonjour'
v alias "$(dire toi)" "bonjour toi"
alias ls='ls'
v alias-recursif "$(ls /tmp/te)" /tmp/te
unalias dire ls
dire 2>/dev/null; v unalias $? 127
echo un > /tmp/nc; set -C; { echo deux > /tmp/nc; } 2>/dev/null; v noclobber "$? $(cat /tmp/nc)" "1 un"; echo trois >| /tmp/nc; v force "$(cat /tmp/nc)" trois; set +C
set -a; AA=1; set +a; v allexport "$(sh -c 'echo $AA')" 1
mkdir /tmp/c2; cd /tmp/c2
printf 'a\nb\nc\n' > f1; printf 'b\nc\nd\n' > f2
v comm "$(comm -12 f1 f2 | tr '\n' ' ')" "b c "
v comm-3col "$(comm f1 f2 | tr '\t\n' '- ')" "a --b --c -d "
printf '1 un\n2 deux\n3 trois\n' > j1; printf '1 one\n3 three\n3 tres\n' > j2
v join "$(join j1 j2 | tr '\n' ';')" "1 un one;3 trois three;3 trois tres;"
v join-a "$(join -a 1 j1 j2 | grep -c .)" 4
printf 'x:1\ny:2\n' > j3; v join-t "$(join -t : j3 j3 | tr '\n' ' ')" "x:1:1 y:2:2 "
v paste "$(paste -d, f1 f2 | tr '\n' ' ')" "a,b b,c c,d "
v paste-s "$(paste -s -d+ f1)" a+b+c
printf '1\n2\n3\n4\n5\n' > cinq; split -l 2 cinq m.
v split "$(cat m.aa | tr '\n' ' ')/$(cat m.ac)" "1 2 /5"
v split-b "$(printf abcdef | split -b 4; cat xab)" ef
v cksum "$(printf 123456789 | cksum)" "930766865 9"
v cksum-vide "$(printf '' | cksum)" "4294967295 0"
printf abcdefgh > d1; dd if=d1 of=d2 bs=2 skip=1 count=2 2>d.err
v dd "$(cat d2)" cdef; v dd-compte "$(head -1 d.err)" "2+0 records in"
v diff-egal "$(diff f1 f1)$?" 0
v diff "$(diff f1 f2 | tr '\n' ';')" "1d0;< a;3a3;> d;"
printf 'a\nB\nc\n' > f3; v diff-change "$(diff f1 f3 | tr '\n' ';')" "2c2;< b;---;> B;"
diff f1 f2 >/dev/null; v diff-code $? 1
chgrp utilisateurs f1; v chgrp "$(ls -l f1 | tr -s ' ' | cut -d' ' -f4)" utilisateurs
chgrp inconnu f1 2>/dev/null; v chgrp-inconnu $? 1
v tty-non "$(echo | tty)" "not a tty"
v ps "$(ps | grep -c 'ps$')" 1
v ps-ef "$(ps -ef | grep -c ' 1     0 .*init')" 1
cd /tmp; rm c2/*; rmdir c2
mkdir /tmp/f; cd /tmp/f
mkdir a a/b; echo un > a/x; echo deux > a/b/y; : > a/.c
cp -R a k; v cp-R "$(cat k/x k/b/y | tr '\n' ' ')" "un deux "
cp -r a k; v cp-R-existant "$(cat k/a/b/y)" deux
cp a z 2>/dev/null; v cp-dossier "$?" 1
cp a/x a/b/y k/b; v cp-plusieurs "$(cat k/b/x k/b/y | tr '\n' ' ')" "un deux "
echo n | cp -i a/b/y a/x 2>/dev/null; v cp-i-non "$(cat a/x)" un
chmod 600 a/x; cp -p a/x p; v cp-p "$(ls -l p | cut -c1-10)" -rw-------
cp a/x a/x 2>/dev/null; v cp-meme "$? $(cat a/x)" "1 un"
v ls-a "$(ls -a a | tr '\n' ' ')" ". .. .c b x "
v ls-A "$(ls -A a | tr '\n' ' ')" ".c b x "
v ls-F "$(ls -F a | tr '\n' ' ')" "b/ x "
v ls-r "$(ls -r a | tr '\n' ' ')" "x b "
v ls-d "$(ls -d a)" a
v ls-R "$(ls -R a | tr '\n' ' ')" "a: b x  a/b: y "
printf 1234567 > a/g; v ls-S "$(ls -S a/g a/x | tr '\n' ' ')" "a/g a/x "
v date-e "$(date +%e | tr -d ' ')" "$(date +%d | sed 's/^0//')"
v ls-l-date "$(ls -l a/x | grep -c ' [A-Z][a-z][a-z] [ 123][0-9] [0-2][0-9]:[0-5][0-9] a/x$')" 1
v ls-l-total "$(ls -l a | head -1 | cut -c1-5)" total
mv a/x a/g p k; v mv-plusieurs "$(ls k | tr '\n' ' ')" "a b g p x "
echo n | mv -i k/g k/p 2>/dev/null; v mv-i-non "$(cat k/g)" 1234567
mv -f k/g k/p; v mv-f "$(cat k/p)" 1234567
mv k/p k/p 2>/dev/null; v mv-meme "$?" 1
rm k 2>/dev/null; v rm-dossier "$?" 1
rm -f absent; v rm-f "$?" 0
echo n | rm -i k/x 2>/dev/null; v rm-i-non "$(cat k/x)" un
rm -r . 2>/dev/null; v rm-point "$?" 1
rm -rf a k z; v rm-rf "$(ls -A)" ""
cd /tmp; rmdir f
mkdir /tmp/g; cd /tmp/g
v fold "$(echo abcdefgh | fold -w 3 | tr '\n' ' ')" "abc def gh "
v fold-s "$(echo 'un deux trois' | fold -s -w 8 | tr '\n' '/')" "un deux /trois/"
v fold-court "$(echo ab | fold)" ab
v cal-titre "$(cal 12 2026 | head -1 | tr -d ' ')" December2026
v cal-1er "$(cal 12 2026 | head -3 | tail -1 | tr -s ' ')" " 1 2 3 4 5"
v cal-bissextile "$(cal 2 2028 | grep -c 29)" 1
v cal-1752 "$(cal 9 1752 | head -3 | tail -1 | tr -s ' ')" " 1 2 14 15 16"
v cal-an "$(cal 2026 | grep -c 'Su Mo')" 4
cal 13 2026 2>/dev/null; v cal-erreur $? 2
v logname "$(logname)" root
v nohup "$(nohup echo bien)" bien
nohup absent 2>/dev/null; v nohup-absent $? 127
seq 30 > n; v more-tube "$(more n | wc -l | tr -d ' ')" 30
stty -a </dev/null >s 2>/dev/null; v stty-pas-terminal $? 1
cd /tmp; rm -r g
rm -r /tmp/u /tmp/te /tmp/nc /tmp/fd
mkdir /tmp/c; cd /tmp/c
v printf-prec "$(printf '%.2s|%+d|%X|%*d|%#o' abc 5 255 3 7 8)" "ab|+5|FF|  7|010"
v printf-b "$(command -v x >/dev/null; printf '%b' 'a\tb' | od -c | head -1 | tr -s ' ')" '0000000 a \t b'
v printf-car "$(printf '%d' "'A")" 65
v printf-bin "$(echo 7 | xargs printf '%03d')" 007
echo bonjour > a; v file "$(file a . | tr '\n' ' ')" "a: ASCII text .: directory "
v file-elf "$(file /bin/boite)" "/bin/boite: ELF 64-bit executable"
pathchk -p bon/nom; v pathchk $? 0
pathchk -p 'a b' 2>/dev/null; v pathchk-car $? 1
v getconf "$(getconf NAME_MAX /) $(getconf INT_MAX)" "59 2147483647"
v time "$( (time -p true) 2>&1 | wc -l | tr -d ' ')" 3
time -p false 2>/dev/null; v time-statut $? 1
printf 'abc\000\001def ghi\n' > b
v uu "$(uuencode b x | uudecode -o /dev/stdout | cksum)" "$(cksum < b)"
v uu64 "$(uuencode -m b x | uudecode -o /dev/stdout | cksum)" "$(cksum < b)"
v uu-forme "$(printf Cat | uuencode x | head -2 | tail -1)" '#0V%T'
v uu64-forme "$(printf Ca | uuencode -m x | head -2 | tail -1)" 'Q2E='
v strings "$(strings -n 5 b)" "def ghi"
v tsort "$(echo 'b c a b d d' | tsort | tr '\n' ' ')" "a b c d "
v expand "$(printf 'a\tb\n' | expand -t 4)" "a   b"
v unexpand "$(printf '        x  y\n' | unexpand | od -c | head -1 | tr -s ' ')" '0000000 \t x y \n'
v asa "$(printf ' un\n0deux\n' | asa | tr '\n' /)" "un//deux/"
logger essai de journal; v logger "$(grep -c 'root: essai de journal' /var/log/messages)" 1
v locale "$(locale charmap)" ANSI_X3.4-1968
mesg n; v mesg "$(mesg)" "is n"; mesg y
v kill-l "$(kill -l 143)" TERM
sleep 5 & kill -s KILL $!; wait $!; v kill-s $? 137
v pr "$(printf '1\n2\n3\n4\n' | pr -t -2 -s: | tr '\n' ' ')" "1:3 2:4 "
v pr-entete "$(echo x | pr -h titre | wc -l | tr -d ' ')" 66
cd /tmp; rm -r c
mkdir /tmp/d; cd /tmp/d
b() { echo "$1" | bc | tr '\n' ' '; }
v bc-base "$(b '2+3*4; (7-10)/2; 10%3; 2^10')" "14 -1 1 1024 "
v bc-echelle "$(b 'scale=5; 1/3; sqrt(2); 1.50+2; -.5*3')" ".33333 1.41421 3.50 -1.5 "
v bc-grand "$(b '2^100')" "1267650600228229401496703205376 "
v bc-bases "$(b 'obase=16; 255; obase=2; 5; obase=10; ibase=16; FF')" "FF 101 255 "
v bc-boucle "$(printf 'define f(n) {\n if (n<=1) return (1)\n return (n*f(n-1))\n}\nf(20)\nfor(i=0;i<3;i++) i\ns=0; while(s<5) s+=2\ns\n' | bc | tr '\n' ' ')" "2432902008176640000 0 1 2 6 "
v bc-tableau "$(printf 'a[3]=7; a[3]*a[3]; length(123.45); scale(1.250)\nx=3; x; (x=4)\n' | bc | tr '\n' ' ')" "49 5 3 3 4 "
printf 'un\ndeux\ntrois\n' > f
printf '2s/deux/DEUX/\n$a\nquatre\n.\n1m$\nw\nq\n' | ed -s f; v ed-edite "$(tr '\n' ' ' < f)" "DEUX trois quatre un "
v ed-affiche "$(printf '/tro/n\n,p\nq\n' | ed -s f | tr '\n\t' '  ')" "2 trois DEUX trois quatre un "
printf 'g/u/s//U/g\n1d\nu\nw\nq\n' | ed -s f; v ed-global "$(tr '\n' ' ' < f)" "DEUX trois qUatre Un "
v ed-taille "$(printf 'q\n' | ed f)" 21
printf 'x\n' | ed -s f >/dev/null; v ed-erreur $? 1
mkdir src src/s; echo salut > src/a; seq 300 > src/s/b; ln src/a src/c; chmod 700 src/a
pax -w -f ar src; v pax-liste "$(pax -f ar | sort | tr '\n' ' ')" "src src/a src/c src/s src/s/b "
v pax-motif "$(pax -f ar 'src/s' | tr '\n' ' ')" "src/s src/s/b "
mkdir x; cd x; pax -r -f ../ar; v pax-extrait "$(cksum < src/s/b)$(cat src/c)" "$(cksum < ../src/s/b)salut"
v pax-droits "$(ls -l src/a | cut -c1-10)" -rwx------
cd ..; mkdir y; pax -rw src y; v pax-copie "$(cat y/src/a; wc -l < y/src/s/b | tr -d ' ')" "salut
300"
v pax-tube "$(pax -w src | pax | wc -l | tr -d ' ')" 5
cd /tmp; rm -r d
mkdir /tmp/e; cd /tmp/e
echo abc > a; link a b; v link "$(cat b)" abc; unlink b; v unlink "$(ls)" a
printf 'x@(#)un 1.0\nrien\n@@(#)deux>z\n' > w; v what "$(what w | tr '\n\t' '  ')" "w:  un 1.0  deux "
what a >/dev/null; v what-rien $? 1
seq 10 > n; v csplit-lignes "$(csplit n 3 8 | tr '\n' ' ')" "4 10 7 "
v csplit-contenu "$(tr '\n' ' ' < xx01)" "3 4 5 6 7 "
rm xx*; csplit -s -f p n '/^4/' '/^9/'; v csplit-motif "$(head -n 1 p01)$(head -n 1 p02)" 49
rm p*; csplit -s n '%^5%' '{0}'; v csplit-saute "$(head -n 1 xx00) $(ls xx* | wc -l | tr -d ' ')" "5 1"
rm xx*; csplit -s n 2 '{3}'; v csplit-repete "$(ls xx* | wc -l | tr -d ' ') $(head -n 1 xx04)" "5 8"
rm xx*; csplit -s n 5 '/zz/' 2>/dev/null; v csplit-erreur "$? $(ls xx* 2>/dev/null | wc -l | tr -d ' ')" "1 0"
seq 4000 > g; s=$(cksum < g); compress g; v compress "$(ls g*)" g.Z
v zcat "$(zcat g | cksum)" "$s"; uncompress g.Z; v uncompress "$(cksum < g) $(ls g*)" "$s g"
v compress-tube "$(compress < g | uncompress | cksum)" "$s"
v compress-12 "$(compress -b 12 < g | uncompress | cksum)" "$s"
printf ab > h; compress h; v compress-inutile "$? $(ls h*)" "2 h"
echo faux > i.Z; uncompress i 2>/dev/null; v uncompress-faux "$? $(ls i*)" "1 i.Z"
cd /tmp; rm -r e
mkdir /tmp/s; cd /tmp/s
v nice-valeur "$(nice)" 0
v nice-commande "$(nice nice) $(nice -n 3 nice) $(nice -n -5 nice)" "10 3 -5"
nice -n 1 absent 2>/dev/null; v nice-absent $? 127
sleep 20 & p=$!; renice -n 7 -p $p; v renice $? 0
v renice-groupe "$(nice -n 4 renice -n 0 -p 99999 2>/dev/null; echo $?)" 1
echo 'renice -n -1 -p $$' | su 1000 2>/dev/null; v renice-refus $? 1
v df-entete "$(df -P / | head -n 1)" "Filesystem 512-blocks Used Available Capacity Mounted on"
v df-ligne "$(set -- $(df -k / | tail -n 1); echo "$1 $(($2 == $3 + $4)) $6")" "memoire 1 /"
echo x > t; exec 3< t; v fuser "$(case " $(fuser t 2>/dev/null) " in *" $$ "*) echo oui;; esac)" oui
exec 3<&-; v fuser-ferme "$(fuser t 2>/dev/null)" ""
kill $p; wait $p 2>/dev/null
v ulimit "$(ulimit) $(ulimit -f)" "131072 131072"
v ulimit-pose "$( (ulimit -f 2; ulimit) )" 2
(ulimit -f 1; dd if=/dev/zero of=g bs=512 count=4 2>/dev/null); v ulimit-xfsz $? 153
v ulimit-taille "$(wc -c < g | tr -d ' ')" 512
echo 'ulimit -f 8; ulimit -f 100' | su 1000 2>/dev/null; v ulimit-remonter $? 1
hash -r; v hash-vide "$(hash)" ""
hash ls cat; v hash "$(hash | sort | tr '\n' ' ')" "/bin/cat /bin/ls "
PATH=/bin; v hash-path "$(hash)" ""
hash absent 2>/dev/null; v hash-absent $? 1
v newgrp "$(printf 'newgrp utilisateurs\nid -g\n' | su 1000)" 100
v newgrp-refus "$(printf 'newgrp root\nid -g; id -u\n' | su 1000 2>/dev/null | tr '\n' ' ')" "1000 1000 "
v newgrp-droits "$(printf 'newgrp\nid\n' | su 1000)" "uid=1000(invite) gid=1000(invite)"
echo 'echo fait-$((6*7)) > /tmp/s/a' | at now 2>/dev/null; sleep 3; v at-now "$(cat a)" fait-42
echo 'echo non' | at now + 2 hours 2>/dev/null; v at-liste "$(at -l | wc -l | tr -d ' ')" 1
at -r $(at -l | cut -f1); v at-retrait "$? $(at -l)" "0 "
echo x | at -t 203001021230 2>m; v at-t "$(cut -d' ' -f4- < m)" "Wed Jan  2 12:30:00 2030"; at -r $(at -l | cut -f1)
echo x | at 25:00 2>/dev/null; v at-faux $? 1
echo 'echo lot > /tmp/s/b' | batch 2>/dev/null; sleep 3; v batch "$(cat b)" lot
echo '1,2 3-5 * * 0 echo x' > c; crontab c; v crontab "$(crontab -l)" "1,2 3-5 * * 0 echo x"
echo '99 * * * * x' | crontab - 2>/dev/null; v crontab-faux "$? $(crontab -l)" "1 1,2 3-5 * * 0 echo x"
crontab -r; crontab -l 2>/dev/null; v crontab-retrait $? 1
echo 'echo "id -u > /tmp/q" | at now' | su 1000 2>/dev/null; sleep 3; v at-utilisateur "$(cat /tmp/q)" 1000
echo 'ls /var/spool/at' | su 1000 2>/dev/null; v spool-ferme $? 1
echo 'at -f /var/spool/cron/root now' | su 1000 2>/dev/null; v at-lecture-refusee $? 1
cd /tmp; rm -r s /tmp/q
v guillemets-arith "$(echo "a $((1+1)) b")" "a 2 b"
v guillemets-imbriques "$(echo "x$(echo "y $((2*(3+1))) )")z")" "xy 8 )z"
rm -rf /tmp/m; mkdir -p /tmp/m/a/b/c; v mkdir-p "$(test -d /tmp/m/a/b/c && mkdir -p /tmp/m/a/b && echo oui)" oui
mkdir /tmp/m/a 2>/dev/null; v mkdir-existe $? 1
mkdir -m 700 /tmp/m/d; v mkdir-m "$(ls -ld /tmp/m/d | cut -c1-10)" drwx------
mkdir -m go-w /tmp/m/e; v mkdir-m-symb "$(ls -ld /tmp/m/e | cut -c1-10)" drwxr-xr-x; rm -r /tmp/m
# liens symboliques
rm -rf /tmp/sl /tmp/sl2; mkdir /tmp/sl; cd /tmp/sl; mkdir d; echo un >d/f
ln -s d ld; ln -s d/f lf; ln -s rien lp
v lien-lit "$(cat lf ld/f | tr '\n' ' ')" "un un "
v lien-test "$(test -h lf && test -L ld && test -d ld && ! test -e lp && test -h lp && echo oui)" oui
v lien-readlink "$(readlink lf)" d/f
readlink d >/dev/null; v lien-readlink-pas-lien $? 1
v lien-realpath "$(realpath lf)" /tmp/sl/d/f
v lien-realpath-dossier "$(realpath ld/../ld/./f)" /tmp/sl/d/f
v lien-realpath-absent "$(realpath ld/neuf)" /tmp/sl/d/neuf
realpath -e ld/neuf 2>/dev/null; v lien-realpath-strict $? 1
v lien-ls "$(ls -l lf | grep -c -- '-> d/f')" 1
v lien-ls-type "$(ls -ld ld | cut -c1)" l
v lien-ls-suit "$(ls ld)" f
v lien-ls-marque "$(ls -F | tr '\n' ' ')" "d/ ld@ lf@ lp@ "
v lien-ls-L "$(ls -lL lf | cut -c1)" -
ln -s b1 b2; ln -s b2 b1; cat b1 2>/dev/null; v lien-boucle $? 1; rm b1 b2
echo deux >lp; v lien-cree-cible "$(cat rien)" deux; rm rien
ln -s ../d d/retour; v lien-relatif "$(cat ld/retour/retour/f)" un
v lien-find "$(find . -type l | sort | tr '\n' ' ')" "./d/retour ./ld ./lf ./lp "
v lien-find-L "$(find -L ld -name f 2>/dev/null)" ld/f
rm d/retour
cp -R /tmp/sl /tmp/sl2; v lien-cp-R "$(readlink /tmp/sl2/ld) $(readlink /tmp/sl2/lf)" "d d/f"
cp lf copie; v lien-cp "$(test -h copie || cat copie)" un
cp -R -L /tmp/sl/ld /tmp/sl2/vrai; v lien-cp-L "$(cat /tmp/sl2/vrai/f)" un
mv lf lf2; v lien-mv "$(readlink lf2) $(cat d/f)" "d/f un"
rm -r /tmp/sl2; ln -s /tmp/sl/d /tmp/sl2; rm -r /tmp/sl2; v lien-rm "$(cat d/f)" un
mkdir a; ln -s ../d a/vers; rm -rf a; v lien-rm-r "$(cat d/f)" un
ln d/f dur; ln -sf d/f ld2; ln -sf dur ld2; v lien-ln-f "$(readlink ld2)" dur
ln -s d/f lf2 2>/dev/null; v lien-existe $? 1
pax -w -f /tmp/sl.tar ld lf2; mkdir x; cd x; pax -r -f /tmp/sl.tar; v lien-pax "$(readlink ld) $(readlink lf2)" "d d/f"; cd ..
ln -s d /tmp/sl/x/dehors; pax -w -f /tmp/sl2.tar d/f; rm -r x; mkdir x; cd x; ln -s ../d d; pax -r -f /tmp/sl2.tar 2>/dev/null; v lien-pax-refus $? 1; cd ..
ln -s /etc /disque/le 2>/dev/null && { v lien-disque "$(test -f /disque/le/passwd && echo oui)" oui; rm /disque/le; }
cd /tmp; rm -r sl sl.tar sl2.tar
# timeout
timeout 5 true; v delai-fini $? 0
timeout 5 sh -c 'exit 7'; v delai-code $? 7
timeout 1 sleep 5; v delai-expire $? 124
timeout 0.2s sleep 5; v delai-decimal $? 124
timeout -p -s INT 1 sleep 5; v delai-preserve $? 130
timeout -k 1 1 sh -c 'trap "" TERM; sleep 9' 2>/dev/null; v delai-k $? 137
timeout -f 1 sleep 5; v delai-devant $? 124
timeout 1 /tmp/absent 2>/dev/null; v delai-absent $? 127
timeout x true 2>/dev/null; v delai-usage $? 125
# messages traduits
mkdir -p /tmp/l/fr/LC_MESSAGES; cd /tmp/l
cat >a.c <<'FIN'
/* gettext("commentaire") */
int main(void) { printf(gettext("bonjour\n")); gettext("de" "ux"); ngettext("un fichier", "%d fichiers", n); dgettext("d", "trois"); }
FIN
xgettext -n -d base a.c; v xg-nombre "$(grep -c '^msgid ' base.po)" 4
v xg-pluriel "$(grep -c '^msgid_plural' base.po) $(grep -c commentaire base.po)" "1 0"
v xg-ligne "$(grep -c '^#: a.c:2' base.po)" 4
xgettext -j -d base a.c; v xg-joint "$(grep -c '^msgid ' base.po)" 4
cat >fr.po <<'FIN'
msgid ""
msgstr "Plural-Forms: nplurals=2; plural=(n > 1);\n"
msgid "hello"
msgstr "salut"
msgid "one file"
msgid_plural "%d files"
msgstr[0] "un fichier"
msgstr[1] "des fichiers"
#, fuzzy
msgid "maybe"
msgstr "peut-etre"
FIN
msgfmt -c -o fr/LC_MESSAGES/essai.mo fr.po; v msgfmt $? 0
export TEXTDOMAINDIR=/tmp/l
v gettext-C "$(gettext essai hello)" hello
v gettext-fr "$(LANG=fr_FR.UTF-8 gettext essai hello)" salut
v gettext-flou "$(LANG=fr gettext essai maybe)" maybe
v ngettext-0 "$(LANG=fr ngettext essai 'one file' '%d files' 0)" "un fichier"
v ngettext-2 "$(LANG=fr ngettext essai 'one file' '%d files' 2)" "des fichiers"
v ngettext-C "$(ngettext essai 'one file' '%d files' 0)" "%d files"
v gettext-s "$(LANG=fr gettext -d essai -s hello hello)" "salut salut"
v gettext-LANGUAGE "$(LANG=de LANGUAGE=es:fr gettext essai hello)" salut
printf 'msgid "a\\n"\nmsgstr "b"\n' >mauvais.po; msgfmt -c -o m.mo mauvais.po 2>/dev/null; v msgfmt-controle $? 1
unset TEXTDOMAINDIR; cd /tmp; rm -r l
ln -s absent /tmp/pend
v realpath-lien-pendant "$(realpath -E /tmp/pend)" /tmp/absent
v readlink-pas-un-lien "$(readlink /etc/passwd 2>&1 >/dev/null | grep -c passwd)" 1
timeout -s kill 1 sleep 5; v timeout-casse $? 137
printf 'gettext("un"); gettext("deux"); autre("trois");\n' >/tmp/x.c; printf 'msgid "un"\nmsgstr ""\n' >/tmp/x.po
xgettext -a -p /tmp -d tout -x /tmp/x.po /tmp/x.c; v xgettext-x "$(grep -c '^msgid' /tmp/tout.po)" 2
xgettext -K '' -K autre -p /tmp -d k /tmp/x.c; v xgettext-K-vide "$(grep '^msgid' /tmp/k.po)" 'msgid "trois"'
rm /tmp/pend /tmp/x.c /tmp/x.po /tmp/tout.po /tmp/k.po
essai_if >/tmp/if.log 2>&1; v interfaces $? 0; cat /tmp/if.log; rm /tmp/if.log
essai_fp >/tmp/fp.log 2>&1; v virgule $? 0; cat /tmp/fp.log; rm /tmp/fp.log
essai_vi >/tmp/vi.log 2>&1; v editeur $? 0; cat /tmp/vi.log; rm /tmp/vi.log
essai_reseau >/tmp/res.log 2>&1; v reseau $? 0; cat /tmp/res.log; rm /tmp/res.log
essai_base >/tmp/base.log 2>&1; v courantes $? 0; cat /tmp/base.log; rm /tmp/base.log
essai_c17 >/tmp/c17.log 2>&1; v compilateur $? 0; cat /tmp/c17.log; rm /tmp/c17.log
essai_devt >/tmp/devt.log 2>&1; v developpement $? 0; cat /tmp/devt.log; rm /tmp/devt.log
essai_plus >/tmp/plus.log 2>&1; v complements $? 0; cat /tmp/plus.log; rm /tmp/plus.log
# crypto, chiffrement, authentification, paquets
essai_crypto; v crypto $? 0
printf abc > /tmp/abc
v sha256sum "$(sha256sum /tmp/abc)" "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad  /tmp/abc"
v sha256sum-entree "$(printf abc | sha256sum | cut -c1-16)" ba7816bf8f01cfea
v sha512sum "$(sha512sum /tmp/abc | cut -c1-32)" ddaf35a193617abacc417349ae204131
sha256sum /tmp/abc > /tmp/somme; v sha-verifie "$(sha256sum -c /tmp/somme)" "/tmp/abc: OK"
echo x >> /tmp/abc; sha256sum -c /tmp/somme >/dev/null; v sha-modifie $? 1
echo phrase > /tmp/p; chiffre -c -p /tmp/p /tmp/abc /tmp/chf; v chiffre "$?" 0
chiffre -d -p /tmp/p /tmp/chf /tmp/clair; v dechiffre "$?,$(cmp /tmp/clair /tmp/abc && echo pareil)" 0,pareil
v shadow-livre "$(cat /etc/shadow)" "root:*
invite:*"
v shadow-droits "$(ls -l /etc/shadow | cut -c1-10)" "-rw-------"
v shadow-ferme "$(echo 'cat /etc/shadow' | su 1000 2>/dev/null)" ""
v su-verrouille "$(echo 'echo | su root' | su 1000 2>/dev/null; echo $?)" 1
v su-root "$(su -c 'id -u' invite)" 1000
echo | login invite 2>/dev/null; v login-verrouille $? 1
printf 'secret1\nsecret1\n' | passwd root; v passwd "$?,$(grep -c '^root:\$p\$20000\$' /etc/shadow)" 0,1
rm /tmp/abc /tmp/somme /tmp/p /tmp/chf /tmp/clair
mkdir -p /tmp/q/usr/bin /tmp/r; echo bonjour > /tmp/q/usr/bin/salut
paquet creer salut /tmp/q /tmp/s.pqt; v paquet-creer $? 0
paquet -r /tmp/r installer /tmp/s.pqt; v paquet-installer "$?,$(cat /tmp/r/usr/bin/salut)" 0,bonjour
v paquet-lister "$(paquet -r /tmp/r lister)" salut
paquet -r /tmp/r installer /tmp/s.pqt 2>/dev/null; v paquet-deux-fois $? 1
paquet -r /tmp/r retirer salut; v paquet-retirer "$?,$([ -e /tmp/r/usr ] && echo reste)" "0,"
printf 'PQT1 mal\nf 644 2 ../hors\nx\n' > /tmp/m.pqt; paquet -r /tmp/r installer /tmp/m.pqt 2>/dev/null; v paquet-remontee "$?,$([ -e /tmp/hors ] && echo sorti)" "1,"
printf 'PQT1 mal\nf 644 2 /tmp/hors\nx\n' > /tmp/m.pqt; paquet -r /tmp/r installer /tmp/m.pqt 2>/dev/null; v paquet-absolu "$?,$([ -e /tmp/hors ] && echo sorti)" "1,"
ln -s /tmp /tmp/r/lien; printf 'PQT1 mal\nf 644 2 lien/hors\nx\n' > /tmp/m.pqt; paquet -r /tmp/r installer /tmp/m.pqt 2>/dev/null; v paquet-par-lien "$?,$([ -e /tmp/hors ] && echo sorti)" "1,"
# wc : un nom par fichier, un total, l'entree standard sans nom
printf 'un deux\ntrois\n' > /tmp/w1; printf 'a b c' > /tmp/w2
v wc-fichier "$(wc /tmp/w1)" "2 3 14 /tmp/w1"
v wc-total "$(wc /tmp/w1 /tmp/w2)" "2 3 14 /tmp/w1
0 3 5 /tmp/w2
2 6 19 total"
v wc-entree "$(wc < /tmp/w1)" "2 3 14"
v wc-tiret "$(wc -l - < /tmp/w1)" "2 -"
v wc-options "$(wc -l /tmp/w1; wc -w /tmp/w1; wc -c /tmp/w1; wc -m /tmp/w1; wc -cl /tmp/w1)" "2 /tmp/w1
3 /tmp/w1
14 /tmp/w1
14 /tmp/w1
2 14 /tmp/w1"
v wc-illisible "$(wc -l /tmp/absent /tmp/w1 2>/dev/null; echo $?)" "2 /tmp/w1
2 total
1"
wc -z /tmp/w1 2>/dev/null; v wc-usage $? 2
rm /tmp/w1 /tmp/w2
# trace des appels
trace -o /tmp/t cat /etc/motd >/dev/null; v trace-statut $? 0
v trace-ouvre "$(grep -c 'open("/etc/motd"' /tmp/t)" 1
v trace-exec "$(grep -c 'execve("/bin/cat"' /tmp/t)" 1
v trace-sortie "$(grep -c ' exit' /tmp/t)" 1
trace -o /tmp/t cat /absent 2>/dev/null; v trace-echec "$?,$(grep -c 'open("/absent".*= -1' /tmp/t)" 1,1
trace -o /tmp/t sh -c 'ls /etc >/dev/null; true'; v trace-fils "$(cut -d' ' -f1 /tmp/t | sort -u | wc -l)" 2
v trace-ecran "$(trace true 2>&1 | grep -c 'execve("/bin/true"')" 1
trace -o /tmp/t su -c 'cat /etc/motd' invite >/dev/null 2>&1
v trace-set-uid "$(grep -c motd /tmp/t)" 1
rm /tmp/t
# psh, second shell
v psh-c "$(psh -c 'echo un deux | wc -w')" 2
v psh-calcul "$(psh -c 'x=6; echo $((x*7))')" 42
v psh-boucle "$(psh -c 'for i in a b c; do printf %s $i; done')" abc
v psh-fonction "$(psh -c 'f() { echo "<$1>"; }; f ok')" "<ok>"
v psh-case "$(psh -c 'case abc.c in *.c) echo c;; *) echo x;; esac')" c
printf 'cat <<FIN\nvaleur $((2+3))\nFIN\n' > /tmp/p.sh; v psh-script "$(psh /tmp/p.sh)" "valeur 5"
v psh-statut "$(psh -c 'false'; echo $?)" 1
# pdp11 : un programme PDP-11 de 0407 octets ecrit a la main (write "bonjour", puis exit)
mkdir -p /tmp/v7/bin
printf '\007\001\020\000\010\000\000\000\000\000\000\000\000\000\000\000' > /tmp/v7/bin/salut
printf '\300\025\001\000\004\211\020\000\010\000\300\025\000\000\001\211bonjour\n' >> /tmp/v7/bin/salut
v pdp11 "$(pdp11 /tmp/v7 /bin/salut)" bonjour
pdp11 /tmp/v7 /bin/absent 2>/dev/null; v pdp11-absent $? 126
rm /tmp/p.sh /tmp/v7/bin/salut
essai_noyau; v noyau $? 0
essai_noyau -c; v ipcs "$(ipcs -qms | grep -c 0x00004242)" 3
ipcrm -Q 0x4242 -M 0x4242 -S 0x4242; v ipcrm "$?,$(ipcs | grep -c 0x0000)" 0,0
# pages de manuel
v man-titre "$(man ls | head -n 1)" "ls - lister des fichiers"
v man-option "$(man grep | grep -c 'ignorer la casse')" 1
man absent 2>/dev/null; v man-absent $? 1
man 2>/dev/null; v man-usage $? 2
v man-k "$(man -k repertoires | grep -c '^mkdir ')" 1
man -k zzzz >/dev/null; v man-k-rien $? 1
v man-deux "$(man pwd echo | grep -c SYNOPSIS)" 2
n_pages=0; for p in /usr/share/man/man1/*.1; do c=${p##*/}; command -v ${c%.1} >/dev/null && n_pages=$((n_pages+1)); done
n_cmd=0; for p in /usr/share/man/man1/*.1; do c=${p##*/}; c=${c%.1}; command -v $c >/dev/null || [ -x /usr/libexec/$c ] || [ -x /rescue/$c ] || n_cmd=$((n_cmd+1)); done
v man-commandes $n_cmd 0
sans=; for p in /bin/*; do c=${p##*/}; case $c in essai*|'[') ;; *) [ -f /usr/share/man/man1/$c.1 ] || sans="$sans $c";; esac; done
v man-toutes "$sans" ""
# options de cat, head, rm, grep, sort, sed, ls
mkdir /tmp/o && cd /tmp/o
printf 'a1\nb2\nc3\nd4\n' > f; printf 'x\n' > g
v cat-u "$(cat -u g - <g | tr '\n' ' ')" "x x "
v head-c "$(head -c 4 f | tr '\n' ' ')" "a1 b"
v head-2 "$(head -n 1 f g | tr '\n' ' ')" "==> f <== a1  ==> g <== x "
mkdir d; rm -d d; v rm-d "$?,$(ls | tr '\n' ' ')" "0,f g "
v rm-v "$(touch h; rm -v h)" "h supprime"
v grep-ee "$(grep -e a -e c f | tr '\n' ' ')" "a1 c3 "
printf 'b\nd\n' > m; v grep-f "$(grep -f m f | tr '\n' ' ')" "b2 d4 "
v grep-Fi "$(grep -Fi B2 f)" b2
grep -s a absent; v grep-s $? 2
printf 'z:10\ny:9\nx:10\n' > s
v sort-k "$(sort -t : -k 2n -k 1,1 s | tr '\n' ' ')" "y:9 x:10 z:10 "
v sort-kr "$(sort -t: -k2,2nr -k1 s | tr '\n' ' ')" "x:10 z:10 y:9 "
v sort-c "$(sort -C s; echo $?; sort -C f; echo $?)" "1
0"
v sort-d "$(printf 'b\n-c\n-a\n' | sort -d | tr '\n' ' ')" "-a b -c "
v sed-N "$(sed 'N;s/\n/+/' f | tr '\n' ' ')" "a1+b2 c3+d4 "
v sed-G "$(sed -n '1!G;h;$p' f | tr '\n' ' ')" "d4 c3 b2 a1 "
v sed-bloc "$(sed -n '2,3{
s/^/>/
p
}' f | tr '\n' ' ')" ">b2 >c3 "
v sed-t "$(echo aaa | sed -e ':x' -e 's/a/b/' -e 'tx')" bbb
v sed-b "$(sed '/b/b
s/^/-/' f | tr '\n' ' ')" "-a1 b2 -c3 -d4 "
printf 's/a/A/\n$d\n' > sc; v sed-f "$(sed -f sc f | tr '\n' ' ')" "A1 b2 c3 "
v sed-c "$(sed '2,3c\
Z' f | tr '\n' ' ')" "a1 Z d4 "
v sed-PD "$(sed '$!N;P;D' f | tr '\n' ' ')" "a1 b2 c3 d4 "
v sed-l "$(printf 'a\tb\n' | sed -n l)" 'a\tb$'
v sed-wr "$(sed -n '1w w' f; sed '1r w' g | tr '\n' ' ')" "x a1 "
mkdir l && touch l/aa l/bb l/cc
v ls-m "$(ls -m l)" "aa, bb, cc"
v ls-C "$(ls -C l)" "aa  bb  cc"
v ls-x "$(COLUMNS=8 ls -x l | tr '\n' ' ')" "aa  bb cc "
v ls-s "$(ls -s l/aa)" "0 l/aa"
cd /; rm -rf /tmp/o
# od
v od-o2 "$(printf AB | od | head -1 | tr -s ' ')" '0000000 041101'
v od-t "$(printf '\001\377' | od -An -t x1d1 | tr -s ' \n' ' ')" ' 01 ff 1 -1 '
v od-jN "$(printf abcdef | od -Ad -j2 -N 3 -c | tr -s ' \n' ' ')" '0000002 c d e 0000005 '
v od-rep "$(head -c 48 /dev/zero | od -Ax | tr -s ' \n' ' ')" '000000 000000 000000 000000 000000 000000 000000 000000 000000 * 000030 '
v od-a "$(printf 'a \n' | od -An -ta | tr -s ' ')" ' a sp nl'
# commandes SCCS
mkdir /tmp/sc && cd /tmp/sc
printf 'un %%I%% %%M%%\n' > a
admin -ia s.a; v sccs-admin $? 0
rm a; v sccs-get "$(get s.a; cat a)" "1.1
un 1.1 a"
chmod u+w a; rm -f a
get -s -e s.a; v sccs-e "$(cat a)" 'un %I% %M%'
get -s -e s.a 2>/dev/null; v sccs-reserve $? 1
v sccs-sact "$(sact s.a | cut -d' ' -f1,2)" "1.1 1.2"
echo deux >> a; v sccs-delta "$(delta -y'ajout de deux' s.a)" 1.2
v sccs-prs "$(prs -d':I: :C:' s.a)" "1.2 ajout de deux"
v sccs-r "$(get -s -p -r1.1 s.a)" "un 1.1 a"
get -s -e s.a; unget -s s.a; v sccs-unget "$?,$(ls)" "0,s.a"
rmdel -r1.2 s.a; v sccs-rmdel "$?,$(get -s -p s.a)" "0,un 1.1 a"
val s.a; v sccs-val $? 0
echo x > b; sccs admin -ib b; rm b; v sccs-face "$(sccs get -s -p b; ls SCCS)" "x
s.b"
# mailx
printf 'bonjour\nDe rien\n' | mailx -s salut "$(id -un)"; echo autre | mailx -s deux "$(id -un)"
mailx -e; v mailx-e $? 0
v mailx-H "$(mailx -H | cut -c1-5,30- | wc -l | tr -d ' ')" 2
v mailx-p "$(printf '1\nx\n' | mailx -N | grep -c -e rien -e bonjour)" 2
printf 'd 1\ns 2 copie\nq\n' | mailx -N >/dev/null; v mailx-d "$(mailx -H | grep -c .),$(grep -c autre copie)" "1,1"
printf 'd 1\nq\n' | mailx -N >/dev/null; mailx -e; v mailx-vide $? 1
cd /; rm -rf /tmp/sc
# gnu, xnu et bsd
mkdir /tmp/g && cd /tmp/g
printf 'a\nb\nc\n' > f; printf '1\n2\n' > g
v tac "$(tac f | tr '\n' ' ')" "c b a "
v tac-s "$(printf 'x:y:z:' | tac -s :)" "z:y:x:"
v tac-b "$(printf ':x:y' | tac -b -s :)" ":y:x"
v shuf "$(shuf f | sort | tr '\n' ' ')" "a b c "
v shuf-n "$(shuf -i 5-9 -n 3 | wc -l | tr -d ' ')" 3
v shuf-e "$(shuf -e seul)" seul
v shuf-r "$(shuf -r -n 4 -e k | tr -d '\n')" kkkk
chmod 640 f
v stat "$(stat -c '%n %s %a %A %U %F' f)" "f 6 640 -rw-r----- root fichier ordinaire"
ln -s f l; v stat-l "$(stat -c %F l)/$(stat -L -c %s l)" "lien symbolique/6"
stat absent 2>/dev/null; v stat-absent $? 1
v sw_vers "$(sw_vers -productName) $(sw_vers | wc -l | tr -d ' ')" "POSIX-NOYAU 3"
v sysctl "$(sysctl -n kern.ostype hw.pagesize | tr '\n' ' ')" "POSIX-NOYAU 4096 "
v sysctl-a "$(sysctl -a | grep -c '^vm\.page')" 2
sysctl kern.ostype=x 2>/dev/null; v sysctl-ecrit $? 1
sysctl kern.absent 2>/dev/null; v sysctl-absent $? 1
v vm_stat "$(vm_stat | grep -c '^Pages ')" 7
v pagesize "$(pagesize)" 4096
v hostinfo "$(hostinfo | grep -c -e '^Processeurs disponibles : 1 sur 1' -e '^Processeur : ' -e '^Memoire : ' -e '^Charge moyenne : ')" 4
v sysctl-mib "$(sysctl -n kern.hz kern.ipc.mach_semaphores | tr '\n' ' ')" "100 32 "
v sysctl-mib-a "$(sysctl -a | grep -c '^machdep\.cpu')" 4
sysctl kern.hz=1 2>/dev/null; v sysctl-mib-ecrit $? 1
sleep 30 & p=$!; sleep 1
v vmmap "$(vmmap $p | grep -c -e '^programme.*r-x' -e '^total : [0-9]* Ko')" 2
v vmmap-pile "$(vmmap $p | grep -c '^pile')" 1
v taskinfo "$(taskinfo $p | grep -c -e '^fils : 1' -e 'endormi' -e '^arrete : non')" 3
kill $p; wait $p 2>/dev/null
vmmap 30000 2>/dev/null; v vmmap-absent $? 1
taskinfo x 2>/dev/null; v taskinfo-usage $? 1
v lsmp "$(lsmp | head -n 1 | cut -c1-5)" genre
v man-lsmp "$(man lsmp | head -n 1 | cut -c1-4)" lsmp
a=$(vm_stat | grep fork | tr -dc 0-9); ( true ) ; b=$(vm_stat | grep fork | tr -dc 0-9); [ $b -gt $a ]; v vm_stat-copies $? 0
v jot "$(jot 4 | tr '\n' ' ')" "1 2 3 4 "
v jot-bornes "$(jot -s , 5 0 1)" "0,0,0,0,1"
v jot-prec "$(jot -s , -p 2 5 0 1)" "0.00,0.25,0.50,0.75,1.00"
v jot-pas "$(jot -s ' ' - 10 2 -4)" "10 6 2"
v jot-mot "$(jot -b o 3 | tr -d '\n')" ooo
v jot-car "$(jot -c -s '' 3 65)" ABC
v jot-w "$(jot -w 'f%03d' -s ' ' 2 7)" "f007 f008"
jot -w '%s' 2 2>/dev/null; v jot-format $? 1
v jot-hasard "$(jot -r 20 3 3 | uniq)" 3
v lam "$(lam f -s - g | tr '\n' ' ')" "a-1 b-2 c- "
v lam-p "$(lam -p 2 g -s '|' f | tr '\n' ' ')" " 1|a  2|b   |c "
v rs "$(jot 6 | rs 2 3 | tr '\n' /)" "1  2  3/4  5  6/"
v rs-t "$(jot 6 | rs -t 2 3 | tr '\n' /)" "1  3  5/2  4  6/"
v rs-T "$(printf '1 2\n3 4\n' | rs -T | tr '\n' /)" "1  3/2  4/"
v rs-C "$(printf 'a:b:c\n' | rs -c : -C , 1 3)" "a,b,c"
v man-gnu "$(man tac | head -n 1 | cut -c1-3)" tac
cd /; rm -r /tmp/g
# options des commandes de fichiers
mkdir /tmp/optf && cd /tmp/optf
printf 'a\nb\nc\n' > f; mkdir -p d/e; printf 'x\n' > d/e/g
chmod 600 f; chmod u+x,go=u f; v chmod-symb "$(stat -c %a f)" 777
chmod a-wx,u+w f; v chmod-moins "$(stat -c %a f)" 644
chmod -R go= d; v chmod-R "$(stat -c %a d/e) $(stat -c %a d/e/g)" "700 600"
chmod -w f; v chmod-w "$(stat -c %a f)" 444; chmod 644 f
chmod z f 2>/dev/null; v chmod-faux $? 2
chown -R invite:invite d; v chown-R "$(stat -c %U:%G d/e/g)" invite:invite
chgrp -R root d; v chgrp-R "$(stat -c %G d/e)" root
mkfifo -m 600 t; v mkfifo-m "$(stat -c %A t)" prw-------
mkdir -p r/s/t; rmdir -p r/s/t; [ -e r ]; v rmdir-p $? 1
touch -c absent; [ -e absent ]; v touch-c $? 1
touch -d 2001-02-03T04:05:06Z f; v touch-d "$(stat -c %Y f)" 981173106
touch -t 200102030405.06 g; touch -r g f; v touch-tr "$(stat -c %y f)" "2001-02-03 04:05:06"
touch -m -d 2002-01-01T00:00:00Z f; v touch-m "$(stat -c %Y f)/$(stat -c %X f)" "1009843200/$(stat -c %X g)"
v env-i "$(env -i A=1 B=2 env | tr '\n' ' ')" "A=1 B=2 "
v env-cmd "$(env Z=9 sh -c 'echo $Z')" 9
env absent-cmd 2>/dev/null; v env-127 $? 127
ln -s d/e l; cd l; v pwd-LP "$(/bin/pwd) $(/bin/pwd -P)" "/tmp/optf/l /tmp/optf/d/e"; cd /tmp/optf
v du-a "$(du -a d | wc -l | tr -d ' ')" 3
v du-s "$(du -s d | wc -l | tr -d ' ')" 1
v du-k "$(du -k f | cut -f1)" 1
printf 'z\n' | tee -i h k >/dev/null; v tee "$(cat h k | tr '\n' ' ')" "z z "
v uniq-f "$(printf '1 a\n2 a\n3 b\n' | uniq -f 1 | tr '\n' ' ')" "1 a 3 b "
v uniq-s "$(printf 'xa\nya\n' | uniq -c -s 1 | tr -d ' ')" 2xa
printf 'abc' > c1; printf 'aXc' > c2; v cmp-l "$(cmp -l c1 c2)" "2 142 130"
cmp -s c1 c2; v cmp-s $? 1
v tail-r "$(tail -r f | tr '\n' ' ')" "c b a "
v tail-rn "$(tail -r -n 2 f | tr '\n' ' ')" "c b "
tail -f f > suivi & sleep 2; echo d >> f; sleep 3; kill $!; v tail-f "$(tr '\n' ' ' < suivi)" "a b c d "
v cut-bn "$(echo abc | cut -n -b 2)" b
v umask-S "$(umask 027; umask -S)" "u=rwx,g=rx,o="
v umask-symb "$(umask 022; umask g+w; umask)" 0002
cd /; rm -rf /tmp/optf
mkdir -p /tmp/cdp/a/b; ln -s a/b /tmp/cdp/l; cd /tmp/cdp/l
v cd-L "$(pwd) $(pwd -P) $PWD" "/tmp/cdp/l /tmp/cdp/a/b /tmp/cdp/l"
cd ..; v cd-pointpoint "$(pwd)" /tmp/cdp
cd -P l; v cd-P "$PWD" /tmp/cdp/a/b
cd /; v cdpath "$(CDPATH=/tmp/cdp; cd a; pwd)" "/tmp/cdp/a
/tmp/cdp/a"
rm -rf /tmp/cdp
# douze commandes de plus dans gnu/ et bsd/
mkdir /tmp/ndz && cd /tmp/ndz
v nproc "$(nproc)" 1
printf abc > f
v md5sum "$(md5sum f)" "900150983cd24fb0d6963f7d28e17f72  f"
v sha1sum "$(sha1sum f)" "a9993e364706816aba3e25717850c26c9cd0d89d  f"
md5sum f > l; v md5sum-c "$(md5sum -c l)" "f: OK"
v md5sum-long "$(dd if=/dev/zero bs=100 count=10 2>/dev/null | md5sum | cut -c1-32)" "ede3d3b685b4e137ba4cb2521329a75e"
truncate -s 1K f; v truncate "$(stat -c %s f)" 1024
truncate -s -1000 f; v truncate-moins "$(stat -c %s f)" 24
truncate -c -s 5 absent; v truncate-c "$?$([ -e absent ] && echo oui)" 0
v printenv "$(A=7 printenv A)" 7
printenv ABSENTE; v printenv-absent $? 1
v whoami "$(whoami)" root
t=$(mktemp); v mktemp "$([ -f $t ] && echo ${#t})" 19
r=$(mktemp -d rXXXXXXXX); v mktemp-d "$([ -d $r ] && echo ${#r})" 9
mktemp court 2>/dev/null; v mktemp-modele $? 1
rm -f $t
v hostname "$(hostname)" noyau
hostname essai.local; v hostname-pose "$(hostname) $(hostname -s) $(uname -n)" "essai.local essai essai.local"
v sysctl-hostname "$(sysctl -n kern.hostname)" essai.local
sysctl kern.hostname=noyau >/dev/null; v sysctl-pose "$(hostname)" noyau
su -c 'hostname pirate' invite 2>/dev/null; v hostname-refus "$? $(hostname)" "1 noyau"
v groups "$(groups root | cut -d' ' -f1)" root
v uptime "$(uptime | grep -c 'en marche depuis .*, charge : [0-9]*\.[0-9][0-9], ')" 1
v column "$(printf 'a\nb\nc\nd\n' | column -c 4 | tr '\n' /)" "a  c/b  d/"
v column-x "$(printf 'a\nb\nc\nd\n' | column -x -c 4 | tr '\n' /)" "a  b/c  d/"
v column-t "$(printf 'a:bb\nccc:d\n' | column -t -s : | tr '\n' /)" "a    bb/ccc  d/"
v hexdump "$(printf abc | hexdump | tr '\n' /)" "0000000 6261 0063/0000003/"
v hexdump-C "$(printf abc | hexdump -C | head -n 1 | tr -s ' ')" "00000000 61 62 63 |abc|"
v hexdump-ns "$(printf abcdef | hexdump -s 2 -n 2 | head -n 1)" "0000002 6463"
v hexdump-etoile "$(dd if=/dev/zero bs=64 count=1 2>/dev/null | hexdump | wc -l | tr -d ' ')" 3
cd /; rm -rf /tmp/ndz
# nl, join, xargs
mkdir /tmp/njx && cd /tmp/njx
printf 'a\n\nb\n' > f
v nl "$(nl f | tr -s ' \t' ' ' | tr '\n' /)" " 1 a/ / 2 b/"
v nl-ba "$(nl -b a -w 2 -s : f | tr '\n' /)" " 1:a/ 2:/ 3:b/"
v nl-v "$(nl -v 5 -i 5 -n rz -w 3 -s . f | head -n 1)" 005.a
v nl-p "$(nl -b pb -w 1 -s : f | tr -d ' ' | tr '\n' /)" "a//1:b/"
printf '1 a\n2 b\n3 c\n' > x; printf '1 X\n3 Z\n4 W\n' > y
v join "$(join x y | tr '\n' /)" "1 a X/3 c Z/"
v join-v "$(join -v 1 x y)" "2 b"
v join-o "$(join -a 2 -e - -o 0,1.2,2.2 x y | tr '\n' /)" "1 a X/3 c Z/4 - W/"
v xargs "$(echo 'a b c' | xargs)" "a b c"
v xargs-n "$(echo 'a b c' | xargs -n 2 | tr '\n' /)" "a b/c/"
v xargs-I "$(printf 'u v\nw\n' | xargs -I @ echo '<@>' | tr '\n' /)" "<u v>/<w>/"
v xargs-L "$(printf 'a b\nc\nd\n' | xargs -L 2 | tr '\n' /)" "a b c/d/"
v xargs-E "$(echo 'a b stop c' | xargs -E stop)" "a b"
v xargs-r "$(printf '' | xargs -r echo rien | wc -l | tr -d ' ')" 0
v xargs-q "$(echo "'a b' c\ d" | xargs -n 1 | tr '\n' /)" "a b/c d/"
echo x | xargs false; v xargs-123 $? 123
echo x | xargs absent 2>/dev/null; v xargs-127 $? 127
v xargs-t "$(echo z | xargs -t echo 2>&1 >/dev/null)" "echo z"
cd /; rm -rf /tmp/njx
# dmesg : le tampon de messages du noyau
v dmesg "$(dmesg | grep -c '\[noyau\] POSIX-NOYAU x86_64')" 1
dmesg -x 2>/dev/null; v dmesg-usage $? 1
v dmesg-c "$(dmesg -c >/dev/null; dmesg | wc -c | tr -d ' ')" 0
# iconv et gencat
mkdir /tmp/ic && cd /tmp/ic
printf 'caf\303\251' > u
v iconv-l1 "$(iconv -f UTF-8 -t LATIN1 u | od -An -tx1 | tr -d ' \n')" 636166e9
v iconv-rt "$(iconv -f UTF-8 -t UTF-16LE u | iconv -f UTF-16LE -t UTF-8)" "$(cat u)"
v iconv-q "$(iconv -f UTF-8 -t ASCII u)" 'caf?'
v iconv-c "$(iconv -c -f UTF-8 -t ASCII u)" caf
printf '\377' | iconv -s -f UTF-8 -t UTF-8; v iconv-faux $? 1
printf '$set 2\n$quote "\n1 "bon\\tjour"\n2 adieu\n' > m
gencat c.cat m; v gencat $? 0
printf '$set 2\n2\n3 encore \\\nsuite\n' > m2; gencat c.cat m2
v gencat-maj "$(gencat - m m2 | wc -c)" "$(wc -c < c.cat)"
cd /; rm -rf /tmp/ic
# pgrep, pkill, killall : sur des sleep lances par ce shell
sleep 30 & a=$!; sleep 30 & b=$!; sleep 1
v pgrep "$(pgrep -x -P $$ sleep | tr '\n' ' ')" "$a $b "
v pgrep-d "$(pgrep -d , -P $$ '^sle')" "$a,$b"
v pgrep-l "$(pgrep -l -n -P $$ sleep)" "$b sleep"
v pgrep-o "$(pgrep -o -P $$ -u root sleep)" $a
pgrep -x slee; v pgrep-aucun $? 1
pgrep 2>/dev/null; v pgrep-usage $? 2
v killall-s "$(killall -s -KILL sleep | tr '\n' /)" "kill -KILL $a/kill -KILL $b/"
pkill -n -P $$ sleep; v pkill $? 0
wait $b; v pkill-signal $? 143
killall -9 sleep; v killall $? 0
wait $a; v killall-signal $? 137
killall sleep 2>/dev/null; v killall-aucun $? 1
# getopt, uuidgen, whereis, colrm, fsync
v getopt "$(getopt ab: -a -bval x y)" "-a -b val -- x y"
v getopt-groupe "$(getopt ab: -ab 2 -- -z)" "-a -b 2 -- -z"
getopt a -z 2>/dev/null; v getopt-inconnue $? 1
u=$(uuidgen)
v uuidgen "$(echo $u | grep -c '^[0-9a-f]\{8\}-[0-9a-f]\{4\}-4[0-9a-f]\{3\}-[89ab][0-9a-f]\{3\}-[0-9a-f]\{12\}$')" 1
v uuidgen-n "$(uuidgen -n 3 | sort -u | wc -l | tr -d ' ')" 3
v whereis "$(whereis colrm)" "colrm: /bin/colrm /usr/share/man/man1/colrm.1"
v whereis-b "$(whereis -b colrm)" "colrm: /bin/colrm"
whereis absent >/dev/null; v whereis-absent $? 1
v colrm "$(echo abcdefg | colrm 3 5)" abfg
v colrm-fin "$(printf 'abcdef\nxy\n' | colrm 3 | tr '\n' /)" "ab/xy/"
v colrm-utf8 "$(printf 'a\303\251b\n' | colrm 2 2)" ab
colrm 0 2>/dev/null </dev/null; v colrm-usage $? 1
echo donnees > /tmp/fs.$$; fsync /tmp/fs.$$; v fsync $? 0
fsync /tmp/absent 2>/dev/null; v fsync-absent $? 1
rm -f /tmp/fs.$$
# defauts trouves en rejouant les cas de contrib/posix-2017
v case-dans-subst "$(echo "$(case a in a) echo case-in-sub;; esac)")" case-in-sub
v subst-doc "$(cat <<FIN
texte ) entre
FIN
)" "texte ) entre"
v read-protege "$(printf 'a\\ b c\n' | { read x y; echo "$x|$y"; })" "a b|c"
v read-reste "$(printf 'k:v:\n' | { IFS=: read a b; echo "$a|$b"; })" "k|v"
v trap-noms "$(trap ':' INT; trap; trap - INT)" "trap -- ':' INT"
x=1; lit_x() { echo $x; }; v affectation-fonction "$(x=2 lit_x) $(x=3 lit_x >/dev/null; echo $x)" "2 1"
v affectation-fonction-rendue "$(x=4 lit_x >/dev/null; x=5 true; echo $x)" 1
v command-v-reserve "$(command -v if)" if
v tilde-affectation "$(HOME=/h; x=~/a:~/b; echo $x)" /h/a:/h/b
v mot-decoupe "$(unset u; printf '<%s>' ${u:-a  b} "${u:-c  d}")" "<a><b><c  d>"
v piege-sortie "$(sh -c "trap 'echo fin' 0; exit 3"; echo $?)" "fin
3"
printf 'alpha\nbeta\n' > /tmp/ed.$$
v ed-g-liste "$(printf 'g/al/a\\\napres\n,p\nQ\n' | ed -s /tmp/ed.$$ | tr '\n' /)" "alpha/apres/beta/"
v ed-G "$(printf 'G/a$/\ns/a/A/\n&\n,p\nQ\n' | ed -s /tmp/ed.$$ | tr '\n' /)" "alpha/beta/Alpha/betA/"
v ed-r-commande "$(printf 'r !echo venu\n,p\nQ\n' | ed -s /tmp/ed.$$ | tr '\n' /)" "alpha/beta/venu/"
v ed-w-commande "$(printf 'w !cat\nQ\n' | ed -s /tmp/ed.$$ | tr '\n' /)" "alpha/beta/"
rm -f /tmp/ed.$$
# bsd : pwait, domainname, number, caesar, pom, nologin, zdump
cd /tmp
sleep 1 & a=$!; v pwait "$(pwait -v $a)" "$a : termine"
sleep 5 & a=$!; pwait -t 1 $a; v pwait-delai $? 124; kill $a; wait $a 2>/dev/null
pwait 9999 2>/dev/null; v pwait-absent $? 1
domainname essai.nis; v domainname "$(domainname)" essai.nis
v domainname-sysctl "$(sysctl -n kern.domainname)" essai.nis
domainname ""; v domainname-vide "$(domainname)" ""
v number "$(number -l 71 1001)" "soixante et onze
mille un"
v number-accord "$(number 80 200000 2000000080 | tr '\n' /)" "quatre-vingts./deux cent mille./deux milliards quatre-vingts./"
v number-zero "$(number -l -- -0)" zero
number 12a 2>/dev/null; v number-faux $? 1
v caesar "$(echo Abc-xyz | caesar 3)" Def-abc
p="Les lettres de cette phrase sont decalees puis retrouvees seules"
v caesar-devine "$(echo $p | caesar 7 | caesar)" "$p"
v pom-nouvelle "$(pom -p 2000-01-06 18:14)" 0
v pom-pleine "$(pom -p 2000-01-21 04:40)" 100
pom hier 2>/dev/null; v pom-faux $? 1
nologin >/dev/null; v nologin $? 1
v zdump "$(zdump -t 0 Europe/Paris 2>/dev/null)" "Europe/Paris  Thu Jan  1 01:00:00 1970 CET"
zdump Terre/Lune 2>/dev/null; v zdump-absent $? 1
# cpio
mkdir -p c/a/b c2 c3 c4; cd c; echo un > a/f; echo deux > a/b/g; ln -s f a/l
find a | cpio -o > ../c.odc; find a | cpio -o -H newc > ../c.newc
v cpio-t "$(cpio -it < ../c.newc | tr '\n' ' ')" "a a/b a/b/g a/f a/l "
cd ../c2; cpio -id < ../c.odc; v cpio-odc "$(cat a/f a/b/g a/l | tr '\n' /)" "un/deux/un/"
cd ../c3; cpio -id < ../c.newc; v cpio-newc "$(cat a/b/g)" deux
cd ../c; find a | cpio -pd ../c4; v cpio-p "$(cat ../c4/a/l)" un
echo ../c/a/f | cpio -o > ../mal; cd ../c3; cpio -i < ../mal 2>/dev/null; v cpio-dehors $? 1
cd /tmp; rm -r c c2 c3 c4 c.odc c.newc mal
# gzip
cp /bin/sh g; gzip -9 g; v gzip-retire "$(ls g g.gz 2>/dev/null)" g.gz
gzip -t g.gz; v gzip-t $? 0
gunzip g.gz; cmp g /bin/sh; v gunzip $? 0
v gzip-filtre "$(echo aaaaaaaaaaaaaaaa | gzip | gzip -d)" aaaaaaaaaaaaaaaa
gzip < /dev/null | gunzip > g0; v gzip-vide "$(wc -c < g0 | tr -d ' ')" 0
# un fichier fait par le gzip de l'hote (dynamique, avec nom)
echo 'H4sICAAAAAAC/2gAS8rPy8ovLVJISVXISVTITUzOyMxLVcjIL0nVUUjCIwciFbkAfvmLaD4AAAA=' | base64 -d > hote.gz
v gzip-hote "$(gunzip -c hote.gz | wc -c | tr -d ' ')" 62
echo pas-gzip > x.gz; gunzip x.gz 2>/dev/null; v gzip-faux "$? $(ls x x.gz 2>/dev/null)" "1 x.gz"
rm -f g g0 hote.gz x.gz
# less, script
v less-tube "$(printf 'a\nb\n' | less | tr '\n' /)" a/b/
awk 'BEGIN{for(i=1;i<=200;i++) print "ligne " i}' > l200
printf q | script -q ts less l200 >/dev/null; v less-debut "$(grep -c 'ligne 200' ts)" 0
printf Gq | script -q ts less l200 >/dev/null; v less-fin "$(grep -c 'ligne 200' ts)" 1
printf '/ligne 150\nq' | script -q ts less l200 >/dev/null; v less-cherche "$(grep -c 'ligne 160' ts)" 1
script -q ts sh -c 'echo dans-$((1+1)); exit 4' >/dev/null; v script-code $? 4
v script "$(grep -c dans-2 ts)" 1
rm -f ts l200
# lockf
v lockf "$(lockf -t 0 lk echo dedans)" dedans
v lockf-retire "$(ls lk 2>/dev/null)" ""
lockf -k lk sleep 2 & sleep 1; lockf -s -t 0 lk echo non; v lockf-pris $? 75
v lockf-attend "$(lockf -t 5 lk echo apres)" apres; wait
lockf lk sh -c 'exit 3'; v lockf-code $? 3
# top, users
v top "$(top -b -s 40 | grep -c ' root .* top$')" 1
v users "$(users)" root
# daemon, service, syslogd
daemon -p d.pid -o d.out sh -c 'echo demon; sleep 30'; sleep 1; v daemon "$(cat d.out)" demon
daemon -p d.pid sleep 1 2>/dev/null; v daemon-deja $? 3
kill $(cat d.pid); sleep 1; v daemon-fin "$(ls d.pid 2>/dev/null)" ""
daemon -r -P s.pid -o r.out echo tour; sleep 2; kill $(cat s.pid); sleep 2
v daemon-relance "$([ $(wc -l < r.out) -ge 2 ] && echo oui)" oui
rm -f d.out r.out
v service-l "$(service -l | tr '\n' ' ')" "cron syslogd "
v service-cron "$(service cron status)" "cron en marche"
service absent start 2>/dev/null; v service-inconnu $? 1
v syslogd-start "$(service syslogd start)" "syslogd lance"
v syslogd-status "$(service syslogd status)" "syslogd en marche"
logger message-collecte; sleep 1; v syslogd-recu "$(grep -c 'root: message-collecte' /var/log/messages)" 1
v syslogd-stop "$(service syslogd stop)" "syslogd arrete"
logger message-direct; v syslog-sans "$(grep -c message-direct /var/log/messages)" 1
# adduser, vipw (les fichiers sont remis en etat ensuite)
cp /etc/passwd pw; cp /etc/group gr; cp /etc/shadow sw
adduser -c Essai essai9 >/dev/null; v adduser "$(grep essai9 /etc/passwd)" "essai9:x:1001:1001:Essai:/home/essai9:/bin/sh"
v adduser-verrou "$(grep essai9 /etc/shadow)" "essai9:*"
v adduser-groupe "$(grep essai9 /etc/group)" "essai9:x:1001:"
adduser essai9 2>/dev/null; v adduser-deja $? 1
adduser 'A:b' 2>/dev/null; v adduser-nom $? 1
printf '#!/bin/sh\nsed s/Essai/Autre/ $1 > v.n; cat v.n > $1\n' > ed.sh; chmod 755 ed.sh
vipw -e ./ed.sh; v vipw "$(grep -c ':Autre:' /etc/passwd)" 1
printf '#!/bin/sh\necho casse >> $1\n' > ed.sh
vipw -e ./ed.sh 2>/dev/null; v vipw-faux "$? $(grep -c casse /etc/passwd)" "1 0"
cat pw > /etc/passwd; cat gr > /etc/group; cat sw > /etc/shadow; rm -r /home/essai9 pw gr sw ed.sh v.n
# chroot
v chroot-noyau "$(essai_lib chroot)" "chroot : 11/11"
mkdir -p j/bin; cp /bin/sh /bin/boite j/bin; ln j/bin/boite j/bin/ls
echo secret > dehors
v chroot "$(chroot j /bin/sh -c 'cd ../..; pwd')" /
v chroot-ls "$(chroot j /bin/sh -c 'ls /../..' | tr '\n' ' ')" "bin "
chroot j /bin/sh -c 'read x < /../tmp/dehors' 2>/dev/null; v chroot-dehors "$([ $? -ne 0 ] && echo refuse)" refuse
su -c 'chroot /tmp/j' 1000 2>/dev/null; v chroot-root $? 1
rm -r j dehors
# fsck
mkfs fs 64 >/dev/null; v fsck-sain "$(fsck fs)" "fsck : 0 defaut(s), 0 laisse(s)"
printf '\001' | dd of=fs bs=1 seek=4096 conv=notrunc 2>/dev/null
fsck -n fs >/dev/null; v fsck-voit $? 4
fsck -y fs >/dev/null; v fsck-repare $? 1
fsck fs >/dev/null; v fsck-apres $? 0
printf '\244\201\0\0' | dd of=fs bs=1 seek=12352 conv=notrunc 2>/dev/null
fsck -y fs >/dev/null; v fsck-orphelin "$(ncheck fs | grep -c orphelin.514)" 1
rm -f fs
# reboot, shutdown : seuls les refus ici (l'arret reel termine la machine)
su -c reboot 1000 2>/dev/null; v reboot-root $? 1
reboot -z 2>/dev/null; v reboot-usage $? 1
shutdown -r 2>/dev/null; v shutdown-usage $? 1
shutdown -k now essai >/dev/null; v shutdown-k "$(grep -c 'avis d.arret dans 0 s : essai' /var/log/messages)" 1
# options et primaires de POSIX.1-2024 : find, ps, dd, tr, logger, pr, read, command, jobs
mkdir -p o/a/b; cd o; echo un > a/f; echo deux > a/b/g; chmod 600 a/f; ln -s f a/l
v find-ou "$(find a -name f -o -name g | sort | tr '\n' ' ')" "a/b/g a/f "
v find-non "$(find a -type f ! -name f)" a/b/g
v find-group "$(find a \( -name f -o -name b \) -a -type f)" a/f
v find-prune "$(find a -name b -prune -o -type f -print)" a/f
v find-depth "$(find a/b -depth | tr '\n' ' ')" "a/b/g a/b "
v find-perm "$(find a -perm 600) $(find a -type f -perm -u+rw | wc -l)" "a/f 2"
v find-size "$(find a -type f -size -4c) $(find a -type f -size 1 | wc -l)" "a/f 2"
touch -t 200001010000 vieux
v find-newer "$(find a/f -newer vieux) $(find vieux -mtime +100) $(find a/f -mtime +1)" "a/f vieux "
v find-qui "$(find a/f -user root -group 0 -links 1) $(find a -nouser -o -nogroup)" "a/f "
v find-path "$(find a -path '*b/g') $(find a -iname F)" "a/b/g a/f"
v find-lot "$(find a -type f -exec echo x {} + | wc -w)" 3
v find-exec "$(find a -type f -exec grep -q deux {} \; -print)" a/b/g
v find-print0 "$(find a -name f -print0 | od -A n -c | tr -d ' ')" 'a/f\0'
v find-ok "$(echo y | find a -name f -ok echo oui {} \; 2>/dev/null)" "oui a/f"
find a -faux >/dev/null 2>&1; v find-erreur $? 2
v ps-o "$(ps -o pid= -p 1 | tr -d ' ')" 1
v ps-o-titre "$(ps -p 1 -o ppid=Pere -o comm | tr -s ' ' | tr '\n' ' ')" " Pere COMMAND  0 init "
v ps-u "$(ps -u root -o user,pid | grep -c '^root *1$') $(ps -U 4242 -o pid=)" "1 "
ps -o inconnu >/dev/null 2>&1; v ps-o-faux $? 2
v dd-casse "$(echo abc | dd conv=ucase 2>/dev/null)" ABC
v dd-swab "$(printf abcd | dd conv=swab 2>/dev/null)" badc
v dd-block "$(printf 'a\nbc\n' | dd cbs=3 conv=block 2>/dev/null)|" "a  bc |"
v dd-unblock "$(printf 'a  bc ' | dd cbs=3 conv=unblock 2>/dev/null | tr '\n' ' ')" "a bc "
v dd-ebcdic "$(printf A | dd conv=ebcdic cbs=1 2>/dev/null | od -A n -t x1 | tr -d ' ')" c1
v dd-ascii "$(printf hello | dd conv=ebcdic cbs=5 2>/dev/null | dd conv=ascii cbs=5 2>/dev/null)" hello
printf abcdef > d6; v dd-ibs "$(dd if=d6 ibs=2 obs=4 2>&1 | tr '\n' ' ')" "abcdef3+0 records in 1+1 records out "
v tr-rep "$(echo abc | tr abc '[x*2]y')" xxy
v tr-rep-reste "$(echo abcd | tr abcd '[z*]')" zzzz
v tr-octal "$(echo aAb | tr '\101' '[=Z=]')" aZb
logger -t essai9 -p user.err -i bonjour
v logger-t "$(grep -c 'essai9\[[0-9]*\]: bonjour' /var/log/messages)" 1
printf 'ligne1\nligne2\n' > m; logger -t essai8 -f m; v logger-f "$(grep -c 'essai8: ligne' /var/log/messages)" 2
printf 'a\tb\n' > t; v pr-e "$(pr -t -e4 t)" "a   b"
v pr-i "$(echo 'a       b' | pr -t -i | od -A n -c | tr -d ' ')" 'a\tb\n'
v pr-f "$(echo x | pr -f | tail -c 1 | od -A n -c | tr -d ' ')" '\f'
v read-d "$(echo a:b | { read -d : x; echo $x; })" a
v command-p "$(PATH=/nulle; command -p ls t)" t
v command-V "$(command -V cd)" "cd : commande interne"
v ps-ef-titre "$(ps -ef | head -1 | tr -s ' ')" "UID PID PPID TTY TIME CMD"
v comm-tirets "$(comm -12 -- m m | wc -l)" 2
split -b 1m m mm; v split-m "$(cat mmaa | wc -l)" 2
echo 'a b b a' > g; tsort -w g >/dev/null 2>&1; v tsort-w $? 1
cp m m2; compress -f m2; compress -d m2.Z; v compress-d "$(cmp m m2 && echo ok)" ok
v locale-k "$(locale -k decimal_point)" 'decimal_point="."'
v getconf-v "$(getconf -v POSIX_V8_LP64_OFF64 LINE_MAX)" 2048
d=$(date -u +%m%d%H%M%Y); date -u 0101000030 && v date-regle "$(date -u +%Y-%m-%d)" 2030-01-01; date -u $d
v jobs-subst "$(sleep 1 & x=$(jobs -p); [ "$x" = $! ] && echo ok; wait)" ok
v set-lettres "$(set -b -h; case $- in *b*h*|*h*b*) echo ok;; esac)" ok
v ulimit-n "$(ulimit -n 6; ulimit -n)" 6
v ps-vsz "$(ps -o tty,vsz | head -1 | tr -s ' ')" "TT VSZ"
printf abc >px; pax -w -x ustar -f pa px; rm px; pax -r -f pa; v pax-ustar "$(cat px)" abc
printf 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n' >cg; cp cg cg2; compress -f -m gzip cg; uncompress cg.gz; v compress-gzip "$(cmp cg cg2 && echo ok)" ok
printf '0 string abc fichier-abc\n' >mg; v file-m "$(file -M mg px)" "px: fichier-abc"
printf 'LC_NUMERIC\ndecimal_point ","\nthousands_sep ""\ngrouping -1\nEND LC_NUMERIC\n' >ld; localedef -c -i ld ./lv >/dev/null 2>&1; v localedef "$([ -s lv ] && echo ok)" ok
v tr-casse "$(echo abc | tr '[:lower:]' '[:upper:]')" ABC
v od-position "$(printf 'abcdefghij' | { cat >of; od -c of +10 | head -1 | tr -s ' '; })" "0000010 i j"
v lp-destination "$(lp -d autre px 2>/dev/null; echo $?)" 1
v stty-g-pas-terminal "$(stty -g </dev/null 2>/dev/null; echo $?)" 1
printf 'un\ndeux\n' >vf; printf 'int x;\nint deux(void)\n{\n}\n' >vc; printf 'deux\tvc\t/^int deux(void)$/\n' >tags; v ex-tag "$(ex -s -t deux -c p </dev/null)" "int deux(void)"
v fold-utf8 "$(printf '\303\251\303\251\303\251\n' | LC_ALL=./lv fold -w 2 | wc -l)" 2
cd ..; rm -r o
cd /
echo "shell : $((n-e))/$n"
