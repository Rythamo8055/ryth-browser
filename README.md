# 1MB WebView (Linux)

A tiny Search/Arc-style browser shell for Linux. The executable is **~66KB**;
the engine is the system **WebKitGTK 4.1**, so this is a 100KB-class app, not a
standalone 100KB browser engine.

```bash
git clone https://github.com/Rythamo8055/1mb-webview.git
cd 1mb-webview
./run.sh
```

The layout is sidebar-first: tabs, pins, spaces and actions live in the rail;
a slim always-visible address bar keeps navigation obvious.

## Features

- Sidebar-first layout with letter avatars, close buttons, a pins row,
  a Personal space label, and a footer for History / Bookmarks / Downloads /
  Settings
- Slim top address bar with back / forward / reload / home and menu
- Real spaces: each space has its own tab set; add and switch spaces from the sidebar, and space names/colors persist across launches
- Dark interface + dark-page injection
- Split view: a visible toggle opens two live 50/50 panes
- Ad-block shield in the top bar; request/cosmetic blocking plus YouTube player-response pruning
- Reading mode
- Find on page
- History, bookmarks, downloads
- Private tabs (ephemeral WebKit context)
- Search-engine picker: DuckDuckGo, Google, Bing, Brave Search, Startpage
- New-tab page with search and shortcuts
- Address-bar shortcuts: `!w`, `!gh`, `!yt`, `!g`, `!ddg`
- Address commands: `:history`, `:bookmarks`, `:downloads`, `:settings`,
  `:dark`, `:light`, `:newtab`, `:private`, `:quit`
- HTTPS-first URL entry, reopen-closed-tab, tab audio indicator
- Web inspector, page zoom per site (stored in `site-rules.ini`)
- WebKit content blocker (network + cosmetic)
- YouTube player-response scriptlet: removes ad placements before the player
  reads them, and hides sponsored cards
- Optional external `~/.config/1mb-webview/adblock.json` for a full
  WebKit-format filter list

## Tests

```bash
./tests/run.sh
```

- **Smoke:** binary size < 1,000,000 B, ELF/deps resolve, fatal-GTK-warning startup/quit.
- **Unit:** 21 checks for URL normalization, `!w`/`!gh`/`!yt`/`!g`, search engines, host parsing, history, settings and space persistence.
- **E2E:** 8 checks on an isolated Xvfb display — navigation, new tab, close tab, find, sidebar, split view, Settings dialog, graceful quit.

The E2E runner needs the local `localhost/x11-e2e` image (xdotool + Xvfb); it starts and removes its own Xvfb container. Setup details are in [tests/README.md](tests/README.md).

## What it is not

- **Not uBlock Origin.** WebKitGTK has no Chrome/Firefox extension APIs. uBO is
  megabytes of code plus constantly updated filter lists, and even it fights
  YouTube changes. Our blocker is a WebKit content blocker plus a YouTube
  scriptlet; it will not catch every stitched ad.
- **Not a standalone browser engine.** `libwebkit2gtk-4.1.so.0` is ~97MB
  installed. The 66KB is our UI and logic only.
- **No Chrome extensions, no macOS-only features** (Touch ID, Keychain,
  iCloud/Handoff, Passkeys, self-updates).

## Build

The host has the WebKitGTK 4.1 runtime and GStreamer codecs, but not the dev
headers. The build runs in a Fedora 45 container:

```bash
./build.sh
```

The script uses the cached `localhost/webview-builder` image when available,
otherwise installs the toolchain in a throwaway `fedora:45` container.

## Run

```bash
./run.sh
./run.sh https://www.youtube.com/
./run.sh "https://www.youtube.com/watch?v=VIDEO_ID"
```

`./run.sh` launches the v2 build. The old single-view 30KB build is kept as
`webview-v1` and `main_v1.c`.

Useful:

```bash
# focus the running window (Wayland)
gdbus call --session --dest io.rythamo.webview \
  --object-path /io/rythamo/webview \
  --method org.gtk.Application.Activate "{}"

# X11 capture/debug
GDK_BACKEND=x11 WEBVIEW_PRINT_XID=1 ./webview
GDK_BACKEND=x11 WEBVIEW_ONTOP=1 ./webview
```

If WebKit’s sandbox fails in your environment:

```bash
WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS=1 ./run.sh
```

## Keyboard

| Keys | Action |
|---|---|
| `Ctrl+T` | New tab |
| `Ctrl+Shift+T` | Reopen closed tab |
| `Ctrl+W` | Close tab |
| `Ctrl+L` | Focus address bar |
| `Ctrl+R` | Reload |
| `Ctrl+F` | Find |
| `Ctrl+D` | Bookmark |
| `Ctrl+H` | History |
| `Ctrl+B` | Bookmarks |
| `Ctrl+J` | Downloads |
| `Alt+Left/Right` | Back / forward |
| `F11` | Fullscreen |

## Ad blocking, honestly

The app blocks common ad/tracker requests and hides common YouTube sponsored
cards. It also prunes `adPlacements` / `playerAds` / `adSlots` from YouTube’s
player response at document start. That is a real blocker, not just a skipper.

It is still best-effort:

- server-side stitched ads (SSAI) cannot be removed by a client-side request
  filter;
- YouTube changes its DOM/player regularly;
- a full uBO-class filter engine does not fit in this shell.

For guaranteed ad-free YouTube, use the **YouTube (ad-free)** link on the new
tab page (Invidious), Firefox + uBlock Origin, or a network-level blocker.

## Size

| | |
|---|---:|
| `webview` (this app) | **65,720 B** |
| WebKitGTK runtime | ~97 MB installed |
| GTK3 | ~24 MB |
| GStreamer codecs | already installed |
