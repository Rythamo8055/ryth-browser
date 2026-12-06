#!/usr/bin/env bash
# Full test entry point: build, smoke, unit, e2e.
set -uo pipefail
cd "$(dirname "$0")/.."

rc=0
say() { printf '\n=== %s ===\n' "$*"; }

say "build"
./build.sh >/tmp/tern-build.log 2>&1 || { echo "build failed"; tail -20 /tmp/tern-build.log; exit 1; }
tail -1 /tmp/tern-build.log

say "smoke"
./tests/smoke.sh || rc=1

say "unit"
IMAGE=localhost/tern-builder
podman image exists "$IMAGE" >/dev/null 2>&1 || IMAGE=localhost/webview-builder
podman image exists "$IMAGE" >/dev/null 2>&1 || IMAGE=fedora:45
podman run --rm --userns=keep-id -v "$PWD:/w:Z" -w /w "$IMAGE" \
    bash -c 'if ! command -v gcc >/dev/null 2>&1; then
                 dnf install -y gcc pkgconf-pkg-config webkit2gtk4.1-devel gtk3-devel >/tmp/dnf.log 2>&1
             fi
             gcc -std=gnu11 -O1 -Wall -Wextra tests/test_unit.c -o tests/test_unit \
                 $(pkg-config --cflags --libs gtk+-3.0 webkit2gtk-4.1) -lm' \
    >/tmp/tern-unit-build.log 2>&1 || { echo "unit build failed"; cat /tmp/tern-unit-build.log; exit 1; }
./tests/test_unit || rc=1

say "e2e"
./tests/e2e.sh || rc=1

say "result"
if [ "$rc" -eq 0 ]; then echo "ALL TESTS PASSED"; else echo "TESTS FAILED"; fi
exit "$rc"
