#!/usr/bin/env bash
# Copyright © 2026 PalindromicBreadLoaf (palindromicbreadloaf@tuta.com)
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   CROSS_BUILD=<build dir> OUT=<output dir> build-dnro-archives.sh
#
# Output: $OUT/$BUILD
set -euo pipefail

SRC="${SRC:-$(cd "$(dirname "$0")/../.." && pwd)}"
BUILD="${CROSS_BUILD:-$SRC/switch/build/cross-zink}"
OUT="${OUT:-${BUILD}-dnro}"
BIN="${DEVKITPRO:-/opt/devkitpro}/devkitA64/bin"

[ -f "$BUILD/compile_commands.json" ] || { echo "ERROR: no build in $BUILD" >&2; exit 1; }
rm -rf "$OUT"; mkdir -p "$OUT/obj"
cd "$BUILD"

for a in $(find src -name '*.a'); do
  "$BIN/aarch64-none-elf-readelf" -rSW "$a" 2>/dev/null | awk -v a="$a" '
    /^File:/ { f = $2; sub(/^[^[]*\[/, "", f); sub(/\]$/, "", f) }
    /R_AARCH64_TLS|\.t(bss|data)/ { hit[f] = 1 }
    END { for (m in hit) print a ":" m }'
done | sort -u > "$OUT/tls-objects.txt"

python3 -I - "$OUT" "$BIN" <<'E'
import json, os, shlex, subprocess, sys
out, bindir = sys.argv[1:3]
cc = {os.path.normpath(e['output']): e for e in json.load(open('compile_commands.json'))}
done = {}
for line in open(out + '/tls-objects.txt'):
    arc, member = line.strip().split(':', 1)
    key = os.path.normpath(member if member.startswith('src/') else os.path.join(os.path.dirname(arc), member))
    e = cc.get(key)
    if not e:
        sys.exit('no compile command for ' + key)
    args = shlex.split(e['command'])
    clean, i = [], 0
    while i < len(args):
        if args[i] in ('-MD', '-MQ', '-MF'):
            i += 1 if args[i] == '-MD' else 2
            continue
        if args[i] == '-o':
            i += 2
            continue
        clean.append(args[i]); i += 1
    obj = os.path.join(out, 'obj', key.replace('/', '_'))
    subprocess.check_call(clean + ['-ftls-model=global-dynamic', '-mtls-dialect=trad', '-o', obj])
    done.setdefault(arc, []).append((member, obj))
# The build's archives are thin, so write full ones from the member list.
for arc, objs in done.items():
    dst = os.path.join(out, arc)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    swap = {os.path.normpath(m if m.startswith('src/') else os.path.join(os.path.dirname(arc), m)): o
            for m, o in objs}
    members = subprocess.check_output([bindir + '/aarch64-none-elf-ar', 't', arc], text=True).split()
    files = [swap.pop(os.path.normpath(m if m.startswith('src/') else os.path.join(os.path.dirname(arc), m)),
                      os.path.abspath(m)) for m in members]
    if swap:
        sys.exit('members not found in ' + arc + ': ' + ', '.join(swap))
    subprocess.check_call([bindir + '/aarch64-none-elf-ar', 'cr', dst] + files)
    print(arc, len(objs))
E

echo "=== TLS model check ==="
bad=0
for a in $(find src -name '*.a'); do
  [ -f "$OUT/$a" ] && a="$OUT/$a"
  if "$BIN/aarch64-none-elf-readelf" -rW "$a" 2>/dev/null | grep -qE 'R_AARCH64_TLS(LE|IE|DESC)'; then
    echo "local/initial-exec or descriptor TLS still in $a"; bad=1
  fi
done
exit $bad
