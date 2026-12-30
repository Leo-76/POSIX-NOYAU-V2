#!/bin/sh
# Round trips through the SCCS utilities: every stored version must come back byte for byte.
cd "$(dirname "$0")/.." || exit 1
bin=$(pwd)/bin
work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT
cd "$work" || exit 1
n=0 fail=0
check() { n=$((n+1)); if ! eval "$2" >/dev/null 2>&1; then fail=$((fail+1)); echo "FAIL $1"; fi; }

# a file that changes in random ways over 40 deltas
awk 'BEGIN { srand(7); for (i = 0; i < 30; i++) print "line " int(rand()*20) }' > f
cp f v1
check create "$bin/admin -if s.f && test -f s.f"
rm -f f
i=2
while [ $i -le 40 ]; do
    "$bin/get" -s -e s.f
    awk -v seed=$i 'BEGIN { srand(seed) } { r = rand(); if (r < 0.07) next; if (r < 0.14) print "new " seed " " int(rand()*9); if (r < 0.20) { print "changed " seed; next } print } END { if (rand() < 0.5) print "tail " seed }' f > f.new
    rm -f f; cp f.new f; cp f v$i
    "$bin/delta" -s -y"change $i" s.f
    i=$((i+1))
done
bad=0 i=1
while [ $i -le 40 ]; do
    "$bin/get" -s -p -k -r1.$i s.f > out; cmp -s out v$i || bad=$((bad+1))
    i=$((i+1))
done
check "forty versions" "test $bad = 0"
check checksum "$bin/val s.f && $bin/admin -h s.f"
check "latest is default" "$bin/get -s -p -k s.f | cmp - v40"
check "sid list" "test \$($bin/prs -e -d':I:' s.f | wc -l) = 40"
check "prs keywords" "test \"\$($bin/prs -r1.3 -d':I: :C:' s.f | head -1)\" = '1.3 change 3'"

# a branch from an old version
check "branch setup" "$bin/admin -fb s.f && $bin/get -s -e -r1.5 s.f"
echo "branch line" >> f; cp f branch
check "branch delta" "$bin/delta -s -y'on a branch' s.f"
check "branch content" "$bin/get -s -p -k -r1.5.1.1 s.f | cmp - branch"
check "trunk untouched" "$bin/get -s -p -k s.f | cmp - v40 && $bin/get -s -p -k -r1.5 s.f | cmp - v5"

# pending edits, unget, rmdel
check "get -e" "$bin/get -s -e s.f && test -w f && $bin/sact s.f | grep -q '^1.40 1.41 '"
check "second edit refused" "! $bin/get -s -e s.f"
check unget "$bin/unget -s s.f && ! test -e f && ! test -e p.f"
check "rmdel inner delta refused" "! $bin/rmdel -r1.7 s.f"
check "rmdel leaf" "$bin/rmdel -r1.40 s.f && $bin/get -s -p -k s.f | cmp - v39 && $bin/val s.f && ! $bin/val -r1.40 s.f"
check "new release" "$bin/get -s -e -r2 s.f && echo two >> f && $bin/delta -s -yrel s.f && test \"\$($bin/get -g s.f)\" = 2.1"

# keywords, flags, users, description
printf '%%W%%\n%%I%% %%M%%\nplain %% text\n' > k
printf 'about this module\n' > d
check "keywords" "$bin/admin -ik -r3 -fmkern -td s.k && rm -f k && $bin/get -s -p s.k > out && printf '@(#)kern\t3.1\n3.1 kern\nplain %% text\n' | cmp - out"
check "description" "test \"\$($bin/prs -d':FD:' s.k | head -1)\" = 'about this module'"
check "authorisation" "$bin/admin -anobody-else s.k && ! $bin/get -s -e s.k && $bin/admin -enobody-else s.k && $bin/get -s -e s.k && $bin/unget -s s.k"
check "corruption detected" "chmod u+w s.k && echo junk >> s.k && ! $bin/val s.k && $bin/admin -z s.k && $bin/val s.k"

# the front end
printf 'a\nb\n' > g; cp g g1
check "sccs create" "$bin/sccs create g && test -f SCCS/s.g && cmp g g1"
check "sccs edit/delget" "$bin/sccs edit -s g && echo c >> g && $bin/sccs delget -s -ymore g && $bin/sccs get -s -p -k g | tail -1 | grep -qx c"
echo "sccs: $n checks, $fail failures"
[ $fail = 0 ]
