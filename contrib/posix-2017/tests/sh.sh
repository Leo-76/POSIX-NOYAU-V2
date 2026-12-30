#!/bin/bash
# Differential tests of bin/sh against dash: same script, compare stdout and exit status.
root=$(cd "$(dirname "$0")/.." && pwd); ours=$root/bin/sh
ref=$(command -v dash) || { echo "shell: dash not found, skipped"; exit 0; }
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
n=0; bad=0
run() { rm -rf "$tmp/w"; mkdir "$tmp/w"; (cd "$tmp/w" && touch b.txt a.txt c.log && timeout 10 "$1" "$tmp/s" one "two words" 3 </dev/null 2>/dev/null; echo "status=$?"); }
while IFS= read -r -d '%' script; do
    script=${script#$'\n'}
    [ -n "${script//[$'\n ']/}" ] || continue
    printf '%s' "$script" > "$tmp/s"
    n=$((n+1))
    a=$(run "$ref"); b=$(run "$ours")
    if [ "$a" != "$b" ]; then bad=$((bad+1)); printf 'FAIL script:\n%s\n--- dash:\n%s\n--- p17:\n%s\n' "$script" "$a" "$b"; fi
done < "$root/tests/sh.cases"
echo "shell: $n scripts, $bad failures"
[ "$bad" = 0 ]
