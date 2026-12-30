#!/bin/sh
# Compare each utility with the one installed on the host.
cd "$(dirname "$0")/.." || exit 1
B=$PWD/bin
T=$(mktemp -d) || exit 1
trap 'chmod -R u+w "$T" 2>/dev/null; rm -rf "$T"' EXIT
export LC_ALL=C TZ=UTC0
cd "$T" || exit 1
printf 'pear 3 x\napple 10 y\n\nbanana 2 z\napple 10 y\n\tfig -1 w\n  kiwi 2.5 v\n' > a
printf 'apple\nbanana\nfig\n' > s1
printf 'banana\ncherry\nfig\nzoo\n' > s2
printf 'a:b:c\nd:e\nnodelim\n:x::\n' > c
seq 1 100 > n
printf 'no newline at end' > nonl
n=0; bad=0
# same "command": run it with the host tool and with ours, compare output and exit status
same() {
    n=$((n + 1))
    a=$(PATH=/usr/bin:/bin sh -c "$1" 2>/dev/null; echo "=$?")
    b=$(PATH=$B:/usr/bin:/bin sh -c "PATH=$B:/usr/bin:/bin; $2" 2>/dev/null; echo "=$?")
    [ "$a" = "$b" ] || { bad=$((bad + 1)); printf 'FAIL: %s\n  host: %s\n  p17:  %s\n' "$2" "$(echo "$a" | head -8)" "$(echo "$b" | head -8)"; }
}
# GNU pads counts with blanks; POSIX specifies single separators, so normalise the host side
loose() { same "$1 | sed 's/^ *//; s/  */ /g'" "$1 | sed 's/^ *//; s/  */ /g'"; }
# run both through env so that shell builtins (echo, printf, test) are not used
both() { same "env $1" "env $1"; }
for c in "cat a s1 nonl" "cat -u a" "head -n 3 a" "head -c 7 a" "head -n 2 a s1" "tail -n 3 a" "tail -n +3 a" "tail -c 5 a" "tail -n 2 nonl" \
    "wc -c nonl" "basename /x/y/z.c .c" "basename /" "basename a/b//" "dirname /x/y/z" "dirname x" \
    "nl a" "nl -ba -w3 -nrz -s: a" "nl -bpap a" "fold -w 5 a" "fold -w 6 -s a" "cut -c 2-4,7 a" "cut -b -3 a" "cut -d : -f 2- c" "cut -d : -f 1,3 -s c" \
    "paste a s1 s2" "paste -d ,; s1 s2 s1" "paste -s -d + n" "comm s1 s2" "comm -12 s1 s2" "comm -3 s1 s2" "uniq a" "sort a" "sort -r a" "sort -u a" "sort -n n" "sort -k 2n a" "sort -k 2nr -k 1 a" "sort -t : -k 2 c" "sort -f -k1,1 a" "sort -b -k 3.1,3.2 a" "sort -d a" "sort -c s1" "sort -c n" \
    "cksum a s1 nonl" "cmp s1 s2" "cmp -s a a" \
    "grep apple a" "grep -c p a s1" "grep -v apple a" "grep -n -i APP a" "grep -x apple s1" "grep -l fig a s1 s2" "grep -E ^(a|b).*[0-9] a" "grep -F -e 2.5 -e -1 a" "grep zzz a" "grep -q apple a" \
    "expr 1 + 2 * 3" "expr ( 1 + 2 ) * 3" "expr abcdef : abc" "expr abcdef : a\\(.*\\)f" "expr 3 > 12" "expr a < b" "expr 0 | 5" "expr 1 - 1" "expr 7 / 0" \
    "test -f a" "test -d a" "test -s nonl -a ! -d a" "test 3 -lt 10" "test abc = abd" "test -n" "test ! -e zz" "test ( x ) -o y" \
    "printf %s:%d\\n a 1 b 2" "printf %5.2f|%-4s|%x\\n 3.14159 ab 255" "printf %b x\\ty\\n" "printf %c%c abc def" "printf %d\\n 0x1f 010 'A" "printf hi" "printf %*d\\n 5 42" \
    "echo a  b   c"; do
    # split on spaces without globbing
    set -f
    # shellcheck disable=SC2086
    set -- $c
    q=""; for w in "$@"; do q="$q '$(printf '%s' "$w" | sed "s/'/'\\\\''/g")'"; done
    set +f
    both "$q"
done
loose 'wc a'; loose 'wc -l a s1'; loose 'uniq -c s1'; loose 'cmp -l s1 s2'
same 'tr a-z A-Z < a' 'tr a-z A-Z < a'
same 'tr -d "[:digit:]" < a' 'tr -d "[:digit:]" < a'
same 'tr -s " " < a' 'tr -s " " < a'
same 'tr -cs "[:alpha:]" "\n" < a' 'tr -cs "[:alpha:]" "\n" < a'
same 'tr "[:lower:]" "[:upper:]" < a' 'tr "[:lower:]" "[:upper:]" < a'
same 'tr abc "[x*]" < a' 'tr abc "[x*]" < a'
same 'tail -n 4 < a' 'tail -n 4 < a'
loose 'uniq -d a; sort a | uniq -u; sort a | uniq -f 1 -c'
same 'cat a | tee t1 t2; cmp t1 a && cat t2' 'cat a | tee t1 t2; cmp t1 a && cat t2'
same 'env -i X=1 Y=2 env' 'env -i X=1 Y=2 env'
same 'mkdir -p d/e/f && touch d/e/f/g && cp -R d d2 && find d2 | sort; rm -r d && ls -A; rm -rf d2' 'mkdir -p d/e/f && touch d/e/f/g && cp -R d d2 && find d2 | sort; rm -r d && ls -A; rm -rf d2'
same 'mkdir m && cp a s1 m && mv m m2 && ls m2; ln -s a l && cat l; ln a h && cmp a h; rm -r m2 l h' 'mkdir m && cp a s1 m && mv m m2 && ls m2; ln -s a l && cat l; ln a h && cmp a h; rm -r m2 l h'
same 'touch f; chmod 640 f; stat -c %a f; chmod u+x,o=r f; stat -c %a f; chmod a-w f; stat -c %a f; rm -f f' 'touch f; chmod 640 f; stat -c %a f; chmod u+x,o=r f; stat -c %a f; chmod a-w f; stat -c %a f; rm -f f'
same 'mkdir -m 700 k; stat -c %a k; rmdir k; mkdir -p x/y; rmdir -p x/y; ls -A' 'mkdir -m 700 k; stat -c %a k; rmdir k; mkdir -p x/y; rmdir -p x/y; ls -A'
same 'touch -t 202401020304.05 f; stat -c %Y f; touch -d 2024-05-06T07:08:09Z f; stat -c %Y f; rm f' 'touch -t 202401020304.05 f; stat -c %Y f; touch -d 2024-05-06T07:08:09Z f; stat -c %Y f; rm f'
same 'mkfifo p; test -p p; echo $?; rm p' 'mkfifo p; test -p p; echo $?; rm p'
same 'sleep 0 && nice -n 5 nice; env kill -l 15' 'sleep 0 && nice -n 5 nice; env kill -l 15'
# sed, find, ls, xargs
for script in 's/a/A/' 's/a/A/g' 's/p/P/2' '/apple/d' '2,4p' '$d' '1!G;h;$!d' 's/\([a-z]*\) \([0-9]*\)/\2 \1/' '/^$/d' 'y/abc/xyz/' '2q' '=' \
    '/apple/,/fig/s/^/> /' '$!N;s/\n/|/' 'N;P;D' 's/[[:digit:]]\{1,\}/<&>/g' 's/x*/-/g' '/pear/{s/3/three/;p;}' '1i\
header' '1a\
after' '2,3c\
changed' 'l' ':a;s/pp/p/;ta' '/kiwi/!b;s/v/V/' 'x;p;x' '0~0p'; do
    [ "$script" = '0~0p' ] && continue
    printf '%s\n' "$script" > script
    same 'sed -f script a' 'sed -f script a'
    same 'sed -n -f script a' 'sed -n -f script a'
done
same 'printf "1\n2\n3\n" | sed -e "s/2/two/w out" -e "r s1"; cat out' 'printf "1\n2\n3\n" | sed -e "s/2/two/w out" -e "r s1"; cat out'
mkdir -p tree/sub/deep tree/other; : > tree/sub/f.c; echo hi > tree/sub/deep/g.h; : > tree/.hidden; ln -s sub tree/link
for c in 'find tree' 'find tree -name "*.c"' 'find tree -type d' 'find tree -depth' 'find tree -name sub -prune -o -print' 'find tree -type f -size 0' \
    'find tree ! -type d -newer a' 'find tree -type f -exec basename {} \;' 'find tree -type f -perm -400' 'find tree -path "*/deep/*" -o -name other' 'find -L tree -name f.c'; do
    same "$c | sort" "$c | sort"
done
same 'find tree -type f -exec echo {} + | tr " " "\n" | sort' 'find tree -type f -exec echo {} + | tr " " "\n" | sort'
for c in 'ls tree' 'ls -a tree' 'ls -A1 tree' 'ls -R tree' 'ls -F tree' 'ls -p tree/sub' 'ls -d tree tree/sub' 'ls -r tree' 'ls -m tree' 'ls -i a'; do same "$c" "$c"; done
loose 'ls -lk tree'; loose 'ls -lnk a s1 s2'
for c in 'xargs < n' 'xargs -n 7 < n' 'xargs -L 3 echo x < s2' 'xargs -I {} echo "<{}>" < a' "printf \"'a b' c\\\\\\\\ d\\n\" | xargs -n1" 'xargs -E fig echo < s2' 'printf "" | xargs echo empty'; do
    same "$c" "$c"
done
# text, identity and encoding tools
printf 'a\tb\n\tc        d\n        e  f\t g\n' > tabs
printf '1 a x\n2 b y\n2 b2 y2\n4 d z\n' > j1; printf '1 A\n2 B\n2 BB\n3 C\n' > j2
head -c 3000 /usr/bin/make > bin
for c in 'strings bin' 'strings -n 8 bin' 'expand tabs' 'expand -t 4 tabs' 'expand -t 3,10,20 tabs' 'unexpand tabs' 'unexpand -a tabs' \
    'join j1 j2' 'join -a 1 -a 2 j1 j2' 'join -v 1 j1 j2' 'join -o 0,1.2,2.2 -e . -a 2 j1 j2' 'uname' 'id' 'id -u' 'id -un' 'id -G' 'id -gn' 'logname' 'tty' \
    'date -u +%Y-%m-%d_%H' 'pathchk -p abc/def' 'pathchk -p a_very_long_component_name'; do
    same "$c" "$c"
done
printf 'a b\nb c\nc d\na c\n' > t1
same 'tsort t1' 'tsort t1'
for c in 'od bin' 'od -c bin' 'od -A x -t x1 bin' 'od -t d2 -N 37 a' 'od -t u4 -j 3 bin' 'od -b a' 'od -c -t x1 a'; do loose "$c"; done
loose 'head -c 64 /dev/zero | od'
same 'split -l 3 a p_; cat p_*; ls p_*; rm p_*' 'split -l 3 a p_; cat p_*; ls p_*; rm p_*'
same 'split -b 100 -a 3 bin q_; ls q_* | wc -w; cat q_* | cksum; rm q_*' 'split -b 100 -a 3 bin q_; ls q_* | wc -w; cat q_* | cksum; rm q_*'
same 'cksum < bin' 'uuencode -m bin x | uudecode -o /dev/stdout | cksum'
loose 'strings -t x bin'
same 'cksum bin' 'uuencode bin x | uudecode -o out.bin; cmp out.bin bin && cksum bin'
echo "utilities: $n comparisons, $bad failures"
[ "$bad" = 0 ]
