#!/usr/bin/env bash
# End-to-end UI test on an isolated Xvfb display.
# Requires podman images: localhost/x11-e2e (xdotool + Xvfb).
set -uo pipefail
cd "$(dirname "$0")/.."

DISPLAY_NUM=:99
IMAGE=localhost/x11-e2e
ART=tests/artifacts
mkdir -p "$ART"
pass=0
fail=0
app_pid=""
xid=""

say() { printf '%s\n' "$*"; }
ok() { pass=$((pass + 1)); say "PASS $*"; }
bad() { fail=$((fail + 1)); say "FAIL $*"; }

cleanup() {
    [ -n "$app_pid" ] && kill "$app_pid" 2>/dev/null || true
    podman rm -f xvfb-e2e >/dev/null 2>&1 || true
}
trap cleanup EXIT

xdo() {
    podman run --rm --userns=keep-id --security-opt label=disable \
        -v /tmp/.X11-unix:/tmp/.X11-unix -e DISPLAY="$DISPLAY_NUM" \
        "$IMAGE" xdotool "$@"
}

title() {
    DISPLAY="$DISPLAY_NUM" xprop -id "$xid" _NET_WM_NAME 2>/dev/null |
        sed -n 's/.*= "\(.*\)"/\1/p'
}

wait_title() {
    local want="$1" i
    for i in $(seq 1 40); do
        case "$(title)" in *"$want"*) return 0;; esac
        sleep 0.5
    done
    return 1
}

navigate() {
    xdo mousemove 700 38 click 1
    sleep 0.2
    xdo key --clearmodifiers ctrl+a
    xdo type --delay 15 "$1"
    sleep 0.2
    xdo key --clearmodifiers Return
}

# Xvfb
podman rm -f xvfb-e2e >/dev/null 2>&1 || true
podman run -d --name xvfb-e2e --security-opt label=disable \
    -v /tmp/.X11-unix:/tmp/.X11-unix "$IMAGE" \
    Xvfb "$DISPLAY_NUM" -screen 0 1280x900x24 -ac >/dev/null
sleep 1
say "Xvfb $DISPLAY_NUM ready"

# App
DISPLAY="$DISPLAY_NUM" GDK_BACKEND=x11 LIBGL_ALWAYS_SOFTWARE=1 \
    WEBKIT_DISABLE_DMABUF_RENDERER=1 RYTH_PRINT_XID=1 \
    ./ryth >/tmp/ryth-e2e-app.log 2>&1 &
app_pid=$!
sleep 4
xid=$(sed -n 's/^XID=//p' /tmp/ryth-e2e-app.log | head -1)
if [ -n "$xid" ]; then ok "app window $xid"; else bad "app did not create a window"; exit 1; fi
if wait_title "Ryth"; then ok "Ryth start page"; else bad "Ryth start page ($(title))"; fi
DISPLAY="$DISPLAY_NUM" import -window "$xid" "$ART/e2e-newtab.png" 2>/dev/null || true

# 1. Navigate
navigate "https://example.com/"
if wait_title "Example Domain"; then ok "navigate example.com"; else bad "navigate example.com ($(title))"; fi
DISPLAY="$DISPLAY_NUM" import -window "$xid" "$ART/e2e-example.png" 2>/dev/null || true

# 2. New tab
xdo key --clearmodifiers ctrl+t
sleep 0.5
navigate "https://www.wikipedia.org/"
if wait_title "Wikipedia"; then ok "new tab + Wikipedia"; else bad "new tab + Wikipedia ($(title))"; fi
DISPLAY="$DISPLAY_NUM" import -window "$xid" "$ART/e2e-wikipedia.png" 2>/dev/null || true

# 3. Close tab
xdo key --clearmodifiers ctrl+w
if wait_title "Example Domain"; then ok "close tab returns to example.com"; else bad "close tab return ($(title))"; fi

# 4. Find + sidebar
xdo key --clearmodifiers ctrl+f
sleep 0.3
xdo type "example"
sleep 0.2
xdo key --clearmodifiers Escape
xdo key --clearmodifiers ctrl+s
sleep 0.4
xdo key --clearmodifiers ctrl+s
sleep 0.4
if kill -0 "$app_pid" 2>/dev/null; then ok "find + sidebar toggle"; else bad "find + sidebar toggle"; fi

# 5. Split view
xdo mousemove 1130 36 click 1
sleep 1.5
if kill -0 "$app_pid" 2>/dev/null; then ok "split view opens"; else bad "split view opens"; fi
DISPLAY="$DISPLAY_NUM" import -window "$xid" "$ART/e2e-split.png" 2>/dev/null || true
xdo mousemove 1130 36 click 1

# 6. Settings dialog
navigate ":settings"
sleep 1
dlg=$(xdo search --name '^Ryth Settings$' 2>/dev/null | head -1)
if [ -n "$dlg" ]; then
    ok "settings dialog opens"
    DISPLAY="$DISPLAY_NUM" import -window "$dlg" "$ART/e2e-settings.png" 2>/dev/null || true
    xdo windowfocus "$dlg"
    xdo key --clearmodifiers Escape
    sleep 0.5
else
    bad "settings dialog opens"
fi

# 7. Close last tab = graceful window close
xdo key --clearmodifiers ctrl+w
for i in $(seq 1 20); do
    kill -0 "$app_pid" 2>/dev/null || break
    sleep 0.25
done
if kill -0 "$app_pid" 2>/dev/null; then
    bad "last tab closes window"
    kill "$app_pid" 2>/dev/null || true
    app_pid=""
else
    wait "$app_pid"
    rc=$?
    app_pid=""
    if [ "$rc" -eq 0 ]; then ok "last tab closes window (exit 0)"; else bad "window exit $rc"; fi
fi

say ""
say "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
