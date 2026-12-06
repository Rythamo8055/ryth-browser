# Tests

Run everything:

```bash
./tests/run.sh
```

That builds Tern, then runs:

| File | What it covers |
|---|---|
| `smoke.sh` | Size <1,000,000 B, ELF/deps, fatal-GTK-warning startup/quit |
| `test_unit.c` | 23 checks: URL/search shortcuts, engines, hosts, history, settings, spaces |
| `e2e.sh` | 9 checks on isolated Xvfb: start page, navigation, tabs, find, sidebar, split, Settings, quit |

E2E needs the local `localhost/x11-e2e` image. Build it once:

```bash
podman run --name xe2e -d fedora:45 sleep infinity
podman exec xe2e bash -c \
  'dnf install -y xdotool xorg-x11-server-Xvfb'
podman commit xe2e localhost/x11-e2e
podman rm -f xe2e
```

`e2e.sh` starts its own Xvfb container on `:99` and removes it afterwards.
Screenshots are written to `tests/artifacts/`, including `e2e-newtab.png`.

The unit test compiles against the same Fedora 45 WebKitGTK headers as the app.
It uses `localhost/tern-builder` if present, otherwise
`localhost/webview-builder`, then a throwaway `fedora:45` container.
