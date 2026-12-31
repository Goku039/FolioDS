#!/bin/sh
# tools/systems-history.sh: system/rootfs/etc/banana/systems.history from git: every "id <TAB> key <TAB> value" that
# an earlier systems.conf of this branch shipped and the current one doesn't. systems-merge treats such a value on the
# card as the image's old default (a card copy made from an older systems.conf.default), not as the user's change, so
# the image's current value wins over it. Run it after changing systems.conf, and commit the result.
#   --check: only say whether the committed file is up to date (exit 1 if not; 0 outside a git checkout)
set -e
cd "$(dirname "$0")/.." || exit 1
export LC_ALL=C	# (sort/comm: the committed file must compare the same on every host, CI's C included)
CHECK=0; [ "$1" = --check ] && CHECK=1
git rev-parse --git-dir >/dev/null 2>&1 || { [ $CHECK = 1 ] && exit 0; echo "not a git checkout" >&2; exit 1; }
# a shallow clone (git clone --depth, a CI checkout without fetch-depth: 0) has only the newest systems.conf files: the
# list made from it would lack the older ones' values. Never written from one (committed, cards copied from an old
# systems.conf.default would keep their old defaults), and not compared: said, not failed as "out of date" - but failed
# in CI, which must check it
if [ "$(git rev-parse --is-shallow-repository 2>/dev/null)" = true ]; then
    m="a shallow clone has not every earlier systems.conf: git fetch --unshallow first"
    [ $CHECK = 1 ] || { echo "systems-history: $m; systems.history is left as it is" >&2; exit 1; }
    [ -n "$CI" ] && { echo "FAIL systems.history can't be checked: $m (CI: actions/checkout's fetch-depth: 0)"; exit 1; }
    echo "note: systems.history not checked: $m"; exit 0
fi
F=system/rootfs/etc/banana/systems.conf
norm() {  # file -> "id\tkey\tvalue" lines, read as systems-merge reads them
    awk 'function trim(s) { sub(/^[ \t\r]+/, "", s); sub(/[ \t\r]+$/, "", s); return s }
    { l = trim($0) } l == "" || substr(l, 1, 1) == "#" { next }
    substr(l, 1, 1) == "[" { id = tolower(trim(substr(l, 2, length(l) - 2))); next }
    id != "" && index(l, "=") { e = index(l, "="); k = tolower(trim(substr(l, 1, e - 1))); v = trim(substr(l, e + 1)); if (k != "" && v != "") printf "%s\t%s\t%s\n", id, k, v }'
}
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
# The old fork at 2e5bedde shipped 32 retired values. Its active defaults
# are already in the root commit. Never seed this from the generated file.
seed=tools/folio/legacy-defaults.tsv
cp "$seed" "$T/history"
git log --format=%H --follow -- "$F" > "$T/commits"
test -s "$T/commits"
while read -r c; do
    git show "$c:$F" > "$T/config"
    norm < "$T/config" >> "$T/history"
done < "$T/commits"
sort -u "$T/history" > "$T/all"
norm < "$F" > "$T/current"
sort -u "$T/current" > "$T/now"
{
    echo "# The values earlier BananaOS systems.conf files shipped and this one doesn't (tools/systems-history.sh, from git):"
    echo "# systems-merge takes such a value on the card for the old default it is, so this image's value is used."
    echo "# id<TAB>key<TAB>value"
    comm -23 "$T/all" "$T/now"
} > "$T/hist"
if [ $CHECK = 1 ]; then
    cmp -s "$T/hist" system/rootfs/etc/banana/systems.history && exit 0
    echo "FAIL system/rootfs/etc/banana/systems.history is out of date: run tools/systems-history.sh"; exit 1
fi
cp "$T/hist" system/rootfs/etc/banana/systems.history
echo "$(grep -vc '^#' system/rootfs/etc/banana/systems.history) old values in system/rootfs/etc/banana/systems.history"
