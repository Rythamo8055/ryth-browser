#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

fail=0
say() { printf '%s\n' "$*"; }

[ -x ryth ] || { say "FAIL ryth binary missing"; exit 1; }
size=$(stat -c %s ryth)
if [ "$size" -lt 1000000 ]; then
    say "PASS size $size B < 1,000,000 B"
else
    say "FAIL size $size B"; fail=1
fi

if file ryth | grep -q 'ELF 64-bit'; then
    say "PASS ELF 64-bit"
else
    say "FAIL not an ELF 64-bit binary"; fail=1
fi

if ldd ryth 2>&1 | grep -q 'not found'; then
    say "FAIL missing shared library"; ldd ryth | grep 'not found'; fail=1
else
    say "PASS all shared libraries resolve"
fi

if [ -n "${DISPLAY:-}" ]; then
    if G_DEBUG=fatal-warnings RYTH_QUIT=1 timeout 8 ./ryth >/tmp/ryth-smoke.log 2>&1; then
        say "PASS startup/quit under fatal GTK warnings"
    else
        say "FAIL startup/quit"; cat /tmp/ryth-smoke.log; fail=1
    fi
else
    say "SKIP display startup (no DISPLAY)"
fi

exit "$fail"
