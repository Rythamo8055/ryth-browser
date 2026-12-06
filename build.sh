#!/usr/bin/env bash
# Build against Fedora 45's WebKitGTK 4.1 headers.
# Uses a cached localhost/webview-builder image when available; otherwise
# installs the toolchain in a throwaway fedora:45 container.
set -euo pipefail
cd "$(dirname "$0")"

IMAGE="${WEBVIEW_BUILD_IMAGE:-}"
if [ -z "$IMAGE" ]; then
  if podman image exists localhost/webview-builder; then
    IMAGE=localhost/webview-builder
  else
    IMAGE=fedora:45
  fi
fi

podman run --rm -v "$PWD:/w:Z" -w /w "$IMAGE" bash -c '
  if ! command -v gcc >/dev/null 2>&1 || ! command -v pkg-config >/dev/null 2>&1; then
    dnf install -y gcc pkgconf-pkg-config webkit2gtk4.1-devel gtk3-devel >/tmp/dnf.log 2>&1
  fi
  gcc -Os -flto -ffunction-sections -fdata-sections \
      -fno-asynchronous-unwind-tables -fno-unwind-tables \
      -fno-stack-protector -fno-ident -fmerge-all-constants \
      -std=gnu11 main.c -o webview \
      $(pkg-config --cflags --libs gtk+-3.0 webkit2gtk-4.1) \
      -Wl,--gc-sections -Wl,-z,noseparate-code -Wl,--build-id=none
  strip -s webview
  objcopy --remove-section=.comment --remove-section=.note.gnu.property \
          --remove-section=.note.ABI-tag webview 2>/dev/null || true
'

printf '\nBuilt: '
stat -c '%n  %s bytes' webview
printf '\nDynamic dependencies:\n'
ldd webview | sed -n '1,12p'
