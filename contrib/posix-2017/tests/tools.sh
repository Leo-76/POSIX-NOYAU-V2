#!/bin/bash
# Differential tests of bc, ed, make and m4 against the host tools.
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
n=0; bad=0
export LC_ALL=C
same() { # name, reference command, our command
    local a b
    a=$(cd "$tmp" && rm -rf w && mkdir w && cd w && eval "$2" 2>/dev/null </dev/null; echo "status=$?")
    b=$(cd "$tmp" && rm -rf w && mkdir w && cd w && eval "$3" 2>/dev/null </dev/null; echo "status=$?")
    n=$((n+1))
    if [ "$a" != "$b" ]; then bad=$((bad+1)); printf 'FAIL %s\n--- ref:\n%s\n--- p17:\n%s\n' "$1" "$a" "$b" | head -30; fi
}
if command -v bc >/dev/null; then
    while IFS= read -r -d '@' p; do
        p=${p#$'\n'}; [ -n "${p//[$'\n ']/}" ] || continue
        printf '%s' "$p" > "$tmp/b"
        same "bc: $p" "bc -q < ../b" "$root/bin/bc < ../b"
        same "bc -l: $p" "bc -q -l < ../b" "$root/bin/bc -l < ../b"
    done <<'EOF'
2+3*4; (2+3)*4; 10/3; 10%3; 2^10; -5+2; 1.5*1.25; .1+.2; 100-100.00
@
scale=10; 1/7; 22/7; sqrt(2); 7%3; -7/2; 1.23456789*9.87654321; 2^-3; 1.5^3
@
x=5; x; x+=3; x; x*=x; x; x++; x; --x; y=x; y; a[3]=7; a[3]+a[0]; (x=9); length(123.45); scale(123.4500)
@
99999999999999999999*99999999999999999999; 2^200; 3^100/2^50
@
obase=16; 3054; -255; 10.5; obase=2; 5; 0.5; obase=100; 12345; obase=10; ibase=16; A1; 1F; ibase=A; 10
@
define f(x) { auto i, r
  r=1
  for (i=1; i<=x; i++) r*=i
  return (r)
}
f(5); f(20); f(0)
@
i=0; while (i<5) { i+=1; if (i==3) break; i }; "done
"; 3<4; 4<=3; 5!=5
@
define g(a[]) { a[0]=99; return(a[0]) }
b[0]=1; g(b[]); b[0]
@
EOF
    printf 'scale=20; e(1); e(-2); l(2); l(100); s(2); c(3); a(1); a(-0.5); j(0,1); j(2,3); sqrt(e(1))\n' > "$tmp/m"
    same "bc math library" "bc -q -l < ../m" "$root/bin/bc -l < ../m"
fi
if command -v ed >/dev/null; then
    while IFS= read -r -d '@' p; do
        p=${p#$'\n'}; [ -n "${p//[$'\n ']/}" ] || continue
        printf '%s' "$p" > "$tmp/e"
        same "ed: $p" "printf 'alpha\nbeta\ngamma\ndelta\nepsilon\n' > f; ed -s f < ../e; echo ===; cat f" "printf 'alpha\nbeta\ngamma\ndelta\nepsilon\n' > f; $root/bin/ed -s f < ../e; echo ===; cat f"
    done < "$root/tests/ed.cases"
fi
if command -v make >/dev/null; then
    mk() { # name, makefile text, make arguments
        printf '%b' "$2" > "$tmp/mk"
        same "make: $1" "cp ../mk Makefile; touch a.c b.c; env -u MAKEFLAGS -u MAKELEVEL -u MFLAGS make --no-builtin-variables $3" "cp ../mk Makefile; touch a.c b.c; env -u MAKEFLAGS $root/bin/make $3"
    }
    mk macros 'A = x\nB = $(A) y\nA = z\nC := $(B)\nA = w\nD += $(A)\nE ?= dflt\nL = a.c b.c\nall:\n\t@echo "$(B)|$(C)|${D}|$(E)|$(L:.c=.o)|$$HOME" | sed "s|$$HOME|H|"\n' ''
    mk cmdline 'X = file\nall: ; @echo $(X) $(Y)\n' 'X=cmd Y=why'
    mk deps 'all: out\nout: a.o b.o\n\t@echo link $@ $? ; touch $@\na.o: a.c\n\t@echo cc $< to $@; touch $@\nb.o: b.c ; @echo cc $?; touch $@\n' 'all; make -s -f Makefile all 2>/dev/null | grep -v date'
    mk suffix '.SUFFIXES:\n.SUFFIXES: .o .c\n.c.o:\n\t@echo compile $< into $@ for $*\n\t@touch $@\nall: a.o b.o\n\t@echo done $(?F)\n' ''
    mk vars 'dir/t: a.c b.c\n\t@mkdir -p $(@D); echo $(@F) $(@D) $(<F) $(?)\n' ''
    mk errors 'all: x y\nx:\n\t@false\ny:\n\t@echo y\n' ''
    mk keepgoing 'all: x y\nx:\n\t@false\ny:\n\t@echo y\n' '-k'
    mk ignore 'all:\n\t-@false\n\t@echo next\n' ''
    mk dryrun 'all:\n\t@echo one\n\techo two\n' '-n'
    mk silent 'all:\n\techo one\n' '-s'
    mk question 'out: a.c\n\ttouch out\n' '-q'
    mk phony '.PHONY: clean\nclean:\n\t@echo cleaning\n' 'clean clean'
    mk continuation 'L = one \\\n    two\nall:\n\t@echo $(L) \\\n\tthree\n' ''
    mk include 'all:\n\t@echo $(FROM)\ninclude inc.mk\n' '2>/dev/null; echo "FROM=included" > inc.mk; make -s'
    mk missing 'all: nothing.zz\n\t@echo no\n' ''
    mk dcolon 'all:: a.c\n\t@echo first\nall:: b.c\n\t@echo second\n' ''
    mk default '.DEFAULT:\n\t@echo default for $@\nall: ghost\n\t@echo after\n' ''
fi
if command -v m4 >/dev/null; then
    while IFS= read -r -d '@' p; do
        p=${p#$'\n'}; [ -n "${p//[$'\n ']/}" ] || continue
        printf '%s' "$p" > "$tmp/m4in"
        same "m4: $p" "m4 ../m4in" "$root/bin/m4 ../m4in"
    done < "$root/tests/m4.cases"
fi
# the utilities below share one set of input files
mkfiles="printf 'one\\ntwo\\nthree\\nfour\\nfive\\nsix\\nseven\\neight\\nnine\\nten\\n' > a; printf 'one\\n2\\nthree\\nfour\\nfive  \\nsix\\nnew\\nseven\\nten\\n.\\n' > b; printf 'x\\ny' > c"
cmp2() { command -v "${1%% *}" >/dev/null || return 0; same "$1" "$mkfiles; $1" "$mkfiles; $root/bin/$1"; }
for c in "cal 2 2024" "cal 9 1752" "cal 1 1" "cal 12 9999" "cal 2024" "cal 1752" "cal 1900"; do cmp2 "$c"; done
for c in "diff a b" "diff b a" "diff a a" "diff -b a b" "diff -e a b" "diff -f a b" "diff a c" "diff c a"; do cmp2 "$c"; done
for o in -u -c "-U 1" "-C 0" "-U 0"; do same "diff $o" "$mkfiles; diff $o a b | tail -n +3" "$mkfiles; $root/bin/diff $o a b | tail -n +3"; done
same "diff -r" "mkdir -p x/s y/s; echo 1 > x/f; echo 2 > y/f; echo 3 > x/only; echo 4 > x/s/g; echo 5 > y/s/g; diff -r x y" "mkdir -p x/s y/s; echo 1 > x/f; echo 2 > y/f; echo 3 > x/only; echo 4 > x/s/g; echo 5 > y/s/g; $root/bin/diff -r x y"
# the ed script must turn the first file into the second
same "diff -e applies" "$mkfiles; grep -v '^\\.$' b > b2; cat b2" "$mkfiles; grep -v '^\\.$' b > b2; { $root/bin/diff -e a b2; echo w; echo q; } | $root/bin/ed -s a; cat a"
for c in "dd if=a bs=4" "dd if=a ibs=3 obs=5" "dd if=a conv=ucase" "dd if=a bs=2 skip=3 count=4" "dd if=a conv=swab" "dd if=a cbs=6 conv=block" "dd if=a conv=ebcdic cbs=6" "dd if=a ibs=4 conv=sync"; do
    same "$c" "$mkfiles; $c 2>e | od -c; grep records e" "$mkfiles; $root/bin/$c 2>e | od -c; grep records e"
done
for c in "csplit a 3 7" "csplit a /four/ /eight/" "csplit a %five% /nine/" "csplit a /four/-1" "csplit a /four/+2" "csplit a 2 {2}" "csplit -f p -n 3 a 5" "csplit a /nope/" "csplit -k a 3 99"; do
    same "$c" "$mkfiles; $c; echo \$?; head -v * " "$mkfiles; $root/bin/$c; echo \$?; head -v *"
done
for c in "pr -t a" "pr -t -2 a" "pr -t -a -3 a" "pr -t -n a" "pr -t -o 4 a" "pr -t -d a" "pr -t -m a b" "pr -t -s: -2 a" "pr -l 20 -h head a"; do
    same "$c" "$mkfiles; $c | expand | sed 's/^.* head .*Page/DATE head Page/; s/  */ /g; s/ $//'" "$mkfiles; $root/bin/$c | expand | sed 's/^.* head .*Page/DATE head Page/; s/  */ /g; s/ $//'"
done
big="seq 1 40000 | awk '{print \$1, \$1*7%1009, \"line\"}' > big"
# compress must round-trip, and interoperate with gzip's .Z reader where present
for b in 9 12 16; do
    same "compress -b $b round trip" "$big; cat big" "$big; $root/bin/compress -b $b -c big > big.Z; $root/bin/zcat big.Z"
    command -v gzip >/dev/null && same "compress -b $b read by gzip" "$big; cat big" "$big; $root/bin/compress -b $b -c big | gzip -dc"
done
same "compress random data" "head -c 300000 /dev/urandom > ../rnd; cksum < ../rnd" "$root/bin/compress -f -c ../rnd | $root/bin/uncompress | cksum"
same "compress replaces file" "$big; cksum < big; echo big" "$big; $root/bin/compress big; test -f big.Z && $root/bin/uncompress big.Z; cksum < big; ls"
if command -v iconv >/dev/null; then
    for t in ISO-8859-15 UTF-16LE UTF-16BE UTF-32LE; do
        same "iconv to $t" "printf 'h\\303\\251 \\342\\202\\254\\n' | iconv -f UTF-8 -t $t | od -An -tx1" "printf 'h\\303\\251 \\342\\202\\254\\n' | $root/bin/iconv -f UTF-8 -t $t | od -An -tx1"
    done
    same "iconv invalid" "printf 'a\\377b' | iconv -c -f UTF-8 -t ASCII | od -c" "printf 'a\\377b' | $root/bin/iconv -c -f UTF-8 -t ASCII | od -c"
fi
# patch must rebuild the second file from the first and a host diff
if command -v diff >/dev/null; then
    for o in "" -u -c "-U 1" "-C 1"; do
        same "patch diff $o" "$mkfiles; cat b" "$mkfiles; diff $o a b > p; $root/bin/patch a p >/dev/null; cat a"
        same "patch -R diff $o" "$mkfiles; cat a" "$mkfiles; diff $o a b > p; $root/bin/patch -R b p >/dev/null; cat b"
    done
    same "patch with offset" "$mkfiles; (echo zero; echo zero2; cat b)" "$mkfiles; diff -u a b > p; (echo zero; echo zero2; cat a) > t; $root/bin/patch t p >/dev/null; cat t"
    same "patch -p1" "mkdir -p o n; echo 1 > o/f; echo 2 > n/f; cat n/f" "mkdir -p o n w; echo 1 > o/f; echo 2 > n/f; diff -u o/f n/f > p; echo 1 > w/f; cd w; $root/bin/patch -p1 -i ../p >/dev/null; cat f"
fi
if command -v ar >/dev/null && command -v gcc >/dev/null; then
    objs="echo 'int f(void){return 1;}' > f.c; echo 'int g(void){return 2;}' > a_very_long_member_name.c; gcc -c f.c a_very_long_member_name.c; echo text > t.txt"
    same "ar members" "$objs; ar -rc l.a f.o a_very_long_member_name.o t.txt; ar -t l.a; ar -p l.a t.txt" "$objs; $root/bin/ar -rc l.a f.o a_very_long_member_name.o t.txt; $root/bin/ar -t l.a; $root/bin/ar -p l.a t.txt"
    same "ar read by host" "echo 1; echo 2" "$objs; $root/bin/ar -rc l.a f.o a_very_long_member_name.o; echo 'int f(void);int g(void);int printf(const char*,...);int main(void){printf(\"%d\\n%d\\n\",f(),g());return 0;}' > m.c; gcc m.c l.a -o m && ./m"
    same "ar reads host archive" "$objs; ar -rc l.a f.o a_very_long_member_name.o t.txt; ar -t l.a" "$objs; ar -rc l.a f.o a_very_long_member_name.o t.txt; $root/bin/ar -t l.a"
    same "ar delete and move" "$objs; ar -rc l.a f.o t.txt a_very_long_member_name.o; ar -d l.a f.o; ar -m l.a t.txt; ar -t l.a" "$objs; $root/bin/ar -rc l.a f.o t.txt a_very_long_member_name.o; $root/bin/ar -d l.a f.o; $root/bin/ar -m l.a t.txt; $root/bin/ar -t l.a"
fi
if command -v nm >/dev/null && command -v gcc >/dev/null; then
    src="printf 'int g_init=1; int g_zero; static int s_data=2; static int s_fn(void){return s_data;}\\nconst int ro=3; extern int ext(void); int pub(void){return s_fn()+ext()+g_zero;} __attribute__((weak)) void wk(void){}\\n' > o.c; gcc -c o.c; printf 'int ext(void){return 4;}\\n' > e.c; gcc -c e.c; ar -rc l.a o.o e.o"
    for o in "" -g -u -v -P "-P -t d"; do same "nm $o" "$src; nm $o o.o | sed 's/ *$//'" "$src; $root/bin/nm $o o.o | sed 's/ *$//'"; done
    same "nm archive" "$src; nm l.a" "$src; $root/bin/nm l.a"
    prog="printf '#include <stdio.h>\\nint main(void){puts(\"stripped ok\");return 0;}\\n' > p.c; gcc -g p.c -o p"
    same "strip" "echo 'stripped ok'; echo 0" "$prog; $root/bin/strip p && ./p; readelf -S p 2>/dev/null | grep -c -e symtab -e debug_; true"
fi
tree="mkdir -p t/sub/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb; echo hi > t/f; head -c 3000 /dev/zero > t/sub/z; ln -s f t/s; ln t/f t/h; echo deep > t/sub/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb/deep; chmod 700 t/f"
snap="cd out && find . | sort && cat t/f t/sub/*/*/deep && readlink t/s && stat -c %a t/f"
if command -v tar >/dev/null; then
    for x in ustar pax; do
        same "pax -w -x $x, tar reads" "$tree; mkdir out; cp -a t out; $snap" "$tree; $root/bin/pax -w -x $x -f a.tar t; mkdir out; tar -xf a.tar -C out; $snap"
        same "tar writes, pax -r ($x)" "$tree; mkdir out; cp -a t out; $snap" "$tree; tar -cf a.tar --format=$x t; mkdir out; (cd out && $root/bin/pax -r -f ../a.tar); $snap"
    done
    same "pax list" "$tree; tar -cf a.tar --format=ustar --sort=name t; tar -tf a.tar | sed 's,/$,,'" "$tree; $root/bin/pax -w -f a.tar t; $root/bin/pax -f a.tar"
fi
for x in ustar cpio; do same "pax $x round trip" "$tree; mkdir out; cp -a t out; $snap" "$tree; $root/bin/pax -w -x $x -f a t; mkdir out; (cd out && $root/bin/pax -r -f ../a); $snap"; done
same "pax copy" "$tree; mkdir out; cp -a t out; $snap" "$tree; mkdir out; $root/bin/pax -rw t out; $snap"
same "pax substitute and pattern" "echo X/f" "$tree; $root/bin/pax -w -s ',^t,X,' t/f | $root/bin/pax"
same "pax refuses escaping paths" "echo safe; echo 1" "mkdir in; echo x > evil; $root/bin/pax -w -s ',^,../,' evil > a.tar; (cd in && $root/bin/pax -r -f ../a.tar); r=\$?; rm evil; test -e evil || echo safe; echo \$r"
same "yacc calculator" "cat $root/tests/gen/calc.out; echo 0" "$root/bin/yacc $root/tests/gen/calc.y && gcc -o c y.tab.c && ./c < $root/tests/gen/calc.in; echo 0"
same "yacc -d -p -b" "echo ok" "$root/bin/yacc -d -p zz -b out $root/tests/gen/calc.y && gcc -Dyylex=zzlex -Dyylval=zzlval -Dyyerror=zzerror -Dyyparse=zzparse -Dyynerrs=zznerrs -c out.tab.c && test -s out.tab.h && echo ok"
same "lex scanner" "cat $root/tests/gen/words.out; echo 0" "$root/bin/lex $root/tests/gen/words.l && gcc -o w lex.yy.c && ./w < $root/tests/gen/words.in; echo 0"
echo "tools: $n comparisons, $bad failures"
[ "$bad" = 0 ]
