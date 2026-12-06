<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/hero-dark.svg?v=6">
  <img src="assets/hero-light.svg?v=6" alt="Ryth Browser — a sub-100KB browser shell for Linux" width="100%">
</picture>

<sub>
<a href="https://github.com/Rythamo8055/ryth-browser">Repository</a>
&nbsp;·&nbsp;
<a href="https://rythamo8055.github.io/ryth-browser/">Demo</a>
&nbsp;·&nbsp;
<a href="https://github.com/Rythamo8055/ryth-browser/releases">Release</a>
&nbsp;·&nbsp;
<a href="tests/README.md">Tests</a>
&nbsp;·&nbsp;
<a href="https://webkitgtk.org/">WebKitGTK</a>
</sub>

</div>

# Ryth Browser — a tiny Linux browser shell

**Small bird. Big engine. No Chromium. No Electron.**

Ryth Browser is a minimal, lightweight Linux desktop browser with tabs, spaces, split view, reader mode, find, history, bookmarks, downloads, private tabs and ad blocking — in a **69,984-byte** C/GTK application. It uses the **WebKitGTK 4.1** engine already installed on your system. No Chromium, no Electron, no bundled runtime.

Ryth Browser is a tiny alternative to Chromium-based browsers and Electron apps for Linux. The sidebar-first layout is inspired by Arc and Search Browser, without the bundled runtime.

Ryth is the shortform; the tern stays as the mascot.

<p align="center">
  <img src="assets/screenshot.png?v=6" alt="Ryth Linux browser start page with sidebar tabs, spaces, search and a coral accent" width="100%">
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/features-dark.svg?v=6">
    <img src="assets/features-light.svg?v=6" alt="Ryth features: tabs and spaces, split view, reader and ad blocking, 69,984 bytes" width="100%">
  </picture>
</p>

<p align="center"><b>Linux</b> · <b>GTK3</b> · <b>WebKitGTK 4.1</b> · <b>69,984 B</b> · <b>36 tests</b> · <b>0 bundled engines</b></p>

**[Watch the 75-second scored feature tour →](https://rythamo8055.github.io/ryth-browser/)** &nbsp;·&nbsp; [MP4](https://github.com/Rythamo8055/ryth-browser/releases/download/v1.1.0/ryth-browser-demo.mp4)  
<sub>Original ambient score · captioned · no third-party music</sub>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/section-shell-dark.svg?v=6">
    <img src="assets/section-shell-light.svg?v=6" alt="01 — The shell" width="100%">
  </picture>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/shell-dark.svg?v=6">
    <img src="assets/shell-light.svg?v=6" alt="Ryth feature map: vertical tabs, spaces, split view, reader mode and ad blocking" width="100%">
  </picture>
</p>

## Features

- **Sidebar-first tabbed browsing** — vertical tabs, pins and real spaces (workspaces) with per-space tab sets.
- **Split view** — two live pages side by side for split-screen browsing.
- **Reader mode + find** — clean article view and in-page search.
- **History, bookmarks and downloads** — stored locally.
- **Private tabs** — ephemeral private browsing sessions.
- **Search engine picker** — DuckDuckGo, Google, Bing, Brave Search and Startpage.
- **Ad blocking** — a built-in ad blocker with WebKit request/cosmetic filters plus YouTube player-response pruning.
- **Keyboard-first** — shortcuts and address commands.
- **Dark UI** — dark interface and dark-page mode.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/section-telemetry-dark.svg?v=6">
    <img src="assets/section-telemetry-light.svg?v=6" alt="02 — Telemetry" width="100%">
  </picture>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/telemetry-dark.svg?v=6">
    <img src="assets/telemetry-light.svg?v=6" alt="Ryth telemetry: 69,984-byte binary, 36 tests, 2,491 lines of C, zero bundled engines" width="100%">
  </picture>
</p>

## Metrics

The numbers are part of the design:

- **69,984 B** stripped binary — **69.98%** of the 100,000-byte budget, with **30,016 B** of headroom.
- **36 tests** — 4 smoke, 23 unit, 9 end-to-end.
- **2,491 lines of C** in one `main.c`; **333 lines of tests**.
- **0 bundled engines**, **0 Chromium**, **0 Electron**; **1 shared WebKitGTK 4.1** runtime.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/section-engine-dark.svg?v=6">
    <img src="assets/section-engine-light.svg?v=6" alt="03 — The engine" width="100%">
  </picture>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/engine-dark.svg?v=6">
    <img src="assets/engine-light.svg?v=6" alt="Ryth architecture: a 69,984-byte shell on the shared WebKitGTK 4.1 engine, with no Chromium and no Electron" width="100%">
  </picture>
</p>

## How it stays tiny

- **Shared engine.** `libwebkit2gtk-4.1.so.0` is already on the machine (~97MB installed); Ryth does not bundle it.
- **One C file.** The UI, tabs, spaces, reader, history, bookmarks, downloads and adblock glue live in `main.c`.
- **Size flags.** `-Os`, LTO, section GC, stripped symbols and removed notes.
- **External filter data.** Adblock rules live in `adblock.json`, not in the binary.
- **No framework runtime.** GTK3 and WebKitGTK are shared libraries.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/section-flight-dark.svg?v=6">
    <img src="assets/section-flight-light.svg?v=6" alt="04 — The flight path" width="100%">
  </picture>
</p>

## Install

Ryth needs WebKitGTK 4.1 and GTK3. Some older Debian/Ubuntu releases only
package WebKitGTK 4.0; use a release with 4.1 or build the engine.

**Fedora**

```bash
sudo dnf install webkit2gtk4.1 gtk3
```

**Debian / Ubuntu**

```bash
sudo apt install libwebkit2gtk-4.1-0 libgtk-3-0
```

**Arch**

```bash
sudo pacman -S webkit2gtk-4.1 gtk3
```

Clone and run:

```bash
git clone https://github.com/Rythamo8055/ryth-browser.git
cd ryth-browser
./run.sh
```

`./run.sh` opens the Ryth start page. Pass any start URL:

```bash
./run.sh https://example.com
```

## Build

Ryth is one C file. Native build:

```bash
make
```

Container build against Fedora 45 WebKitGTK headers:

```bash
./build.sh
```

Both produce `./ryth`. Build dependencies:

```bash
# Fedora
sudo dnf install gcc make pkgconf-pkg-config webkit2gtk4.1-devel gtk3-devel

# Debian / Ubuntu
sudo apt install build-essential pkg-config libwebkit2gtk-4.1-dev libgtk-3-dev

# Arch
sudo pacman -S base-devel webkit2gtk-4.1 gtk3
```

## Desktop entry

Optional install for an app-menu entry and icon:

```bash
install -Dm755 ryth ~/.local/bin/ryth
install -Dm644 assets/ryth.svg ~/.local/bin/ryth.svg
install -Dm644 assets/ryth.svg ~/.local/share/icons/hicolor/scalable/apps/ryth.svg
install -Dm644 ryth.desktop ~/.local/share/applications/ryth.desktop
update-desktop-database ~/.local/share/applications 2>/dev/null || true
```

Make sure `~/.local/bin` is in your `PATH`, then launch **Ryth** from your app menu or run `ryth`.

## Keyboard shortcuts

| Action | Shortcut |
|---|---|
| New tab | `Ctrl+T` |
| Close tab | `Ctrl+W` |
| Reopen closed tab | `Ctrl+Shift+T` |
| Focus address bar | `Ctrl+L` |
| Find on page | `Ctrl+F` |
| Reload | `Ctrl+R` |
| Bookmark page | `Ctrl+D` |
| History | `Ctrl+H` |
| Bookmarks | `Ctrl+B` |
| Downloads | `Ctrl+J` |
| Toggle sidebar | `Ctrl+S` |
| Back / forward | `Alt+Left` / `Alt+Right` |
| Fullscreen | `F11` |

## Address commands

| Command | Action |
|---|---|
| `:history` | Open history |
| `:bookmarks` | Open bookmarks |
| `:downloads` | Open downloads |
| `:settings` | Open Ryth Settings |
| `:reader` | Toggle reader mode |
| `:dark` / `:light` | Switch theme |
| `:newtab` | New tab |
| `:private` | New private tab |
| `:quit` | Quit Ryth |

Address shortcuts: `!w` Wikipedia, `!gh` GitHub, `!yt` YouTube, `!g` Google, `!ddg` DuckDuckGo.

## FAQ

### Is Ryth a Chromium browser?

No. Ryth is a C/GTK3 shell on the system **WebKitGTK 4.1** engine. It does not bundle Chromium or Electron. If you want a lightweight Chrome alternative on Linux without a bundled engine, Ryth is aimed at that gap.

### Is Ryth an Arc browser alternative?

It shares the sidebar-first layout, spaces and split view, but Ryth is a Linux-only C/GTK shell on WebKitGTK — not a Chromium-based Arc clone.

### Why is the binary only 69,984 bytes?

The engine is shared, not bundled. The app is one C file built with `-Os`, LTO and section GC, then stripped. Adblock data is external.

### Does Ryth block ads like uBlock Origin?

No. It uses WebKit request/cosmetic filters plus a YouTube player-response scriptlet. It is best-effort; stitched video ads can remain. The start page links to an Invidious fallback for YouTube.

### Does Ryth work on Windows or macOS?

No. Ryth targets Linux with GTK3 and WebKitGTK 4.1.

### Does Ryth support Chrome extensions?

No. It is a WebKitGTK browser, not Chromium.

### Is Ryth private?

Private tabs use an ephemeral WebKit context. History, bookmarks and downloads stay local, and Ryth has no telemetry.

### Is Ryth good for old or low-RAM Linux machines?

Ryth adds almost no runtime of its own, but WebKitGTK still uses memory. It is a lightweight shell, not a replacement for the engine.

## Limits

- **The engine is shared.** `libwebkit2gtk-4.1.so.0` is about 97MB installed; the 69,984 bytes are this UI and logic.
- **Ads are best-effort.** WebKit filters and YouTube pruning are not uBlock Origin.
- **Linux/GTK3 only.** No Chrome extensions, no macOS-only services.
- **No sync or accounts.** Tabs, spaces, history and bookmarks are local.

## Contributing

Issues and PRs are welcome. If Ryth is useful, a star helps more Linux users find it.

<sub>Upgrading from 1MB WebView or Tern? Ryth copies the old config, history and bookmarks into `~/.config/ryth` and `~/.local/share/ryth` on first launch.</sub>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/footer-dark.svg?v=6">
    <img src="assets/footer-light.svg?v=6" alt="Ryth Browser — small bird, big engine. A sub-100KB Linux browser shell." width="100%">
  </picture>
</p>

<div align="center">
<sub>Built by <a href="https://vishnuvardhanm.vercel.app">M Vishnu Vardhan / Rythamo</a></sub>
</div>
