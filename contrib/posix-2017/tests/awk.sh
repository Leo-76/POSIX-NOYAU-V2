#!/bin/bash
# Differential tests of bin/awk against the host awk.
root=$(cd "$(dirname "$0")/.." && pwd); ours=$root/bin/awk
ref=$(command -v gawk || command -v mawk || command -v awk) || { echo "awk: no reference, skipped"; exit 0; }
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
printf 'alice 30 paris\nbob 25 lyon\ncarol 41 paris\n\ndave 7 nice\n' > "$tmp/in"
printf 'a:b::c\n1:2:3\n' > "$tmp/colon"
printf 'k1\nv1\n\n\nk2\nv2\n' > "$tmp/para"
n=0; bad=0
while IFS= read -r -d '@' prog; do
    prog=${prog#$'\n'}; [ -n "${prog//[$'\n ']/}" ] || continue
    printf '%s' "$prog" > "$tmp/p"; n=$((n+1))
    a=$(cd "$tmp" && LC_ALL=C timeout 10 "$ref" -f p in 2>/dev/null; echo "status=$?")
    b=$(cd "$tmp" && LC_ALL=C timeout 10 "$ours" -f p in 2>/dev/null; echo "status=$?")
    if [ "$a" != "$b" ]; then bad=$((bad+1)); printf 'FAIL program:\n%s\n--- ref:\n%s\n--- p17:\n%s\n' "$prog" "$a" "$b"; fi
done < "$root/tests/awk.cases"
echo "awk: $n programs, $bad failures"
[ "$bad" = 0 ]
