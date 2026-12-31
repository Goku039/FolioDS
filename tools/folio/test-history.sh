#!/bin/sh
# Exercise migration as a standalone Git repository, including future defaults.
set -eu
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export CI=true
sh tools/systems-history.sh --check
seed=tools/folio/legacy-defaults.tsv
printf '%s  %s\n' f2cf1343bf5bd4d746730b6efe654091c9408c48d455dd30dc3f9abc48516153 "$seed" | sha256sum -c -
dir=system/rootfs/etc/banana
mkdir -p "$tmp/root/tools/folio" "$tmp/root/$dir"
cp "$seed" "$tmp/root/$seed"
cp tools/systems-history.sh "$tmp/root/tools/"
cd "$tmp/root"
git init -q -b main
git config user.name Fixture
git config user.email fixture@example.invalid
git config commit.gpgsign false
printf '[example]\nperf=original\n' > "$dir/systems.conf"
git add .
git commit -qm import
sh tools/systems-history.sh
tail -n +4 "$dir/systems.history" > "$tmp/rows"
cmp "$seed" "$tmp/rows"
sh tools/systems-history.sh --check
cp "$dir/systems.history" "$tmp/first"
reject() {
    if sh tools/systems-history.sh --check > "$tmp/failure" 2>&1; then
        echo "Unexpected pass for $1" >&2
        exit 1
    fi
    grep -q "$1" "$tmp/failure"
}
sed -i '$d' "$dir/systems.history"
reject 'out of date'
printf '[example]\nperf=changed\n' > "$dir/systems.conf"
cp "$tmp/first" "$dir/systems.history"
reject 'out of date'
sh tools/systems-history.sh
grep -Fxq "$(printf 'example\tperf\toriginal')" "$dir/systems.history"
git add "$dir"
git commit -qm change
sh tools/systems-history.sh --check
printf '[example]\nperf=original\n' > "$dir/systems.conf"
sh tools/systems-history.sh
grep -Fxq "$(printf 'example\tperf\tchanged')" "$dir/systems.history"
if grep -Fxq "$(printf 'example\tperf\toriginal')" "$dir/systems.history"; then exit 1; fi
git clone -q --depth=1 "file://$tmp/root" "$tmp/shallow"
cd "$tmp/shallow"
reject 'shallow clone'
echo 'Upgrade defaults passed, including change, reversion, stale data and shallow CI.'
