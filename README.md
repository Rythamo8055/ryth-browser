<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/hero-dark.svg">
  <img src="assets/hero-light.svg" alt="Tern — a sub-100KB browser shell for Linux" width="100%">
</picture>

<sub>
<a href="https://github.com/Rythamo8055/tern-browser">Repository</a>
&nbsp;·&nbsp;
<a href="https://github.com/Rythamo8055/tern-browser/releases">Release</a>
&nbsp;·&nbsp;
<a href="tests/README.md">Tests</a>
&nbsp;·&nbsp;
<a href="https://webkitgtk.org/">WebKitGTK</a>
</sub>

</div>

## What it is

Tern is a compact browser shell for Linux. Tabs, spaces, split view, reader
mode, find, history, bookmarks, downloads, private tabs and ad blocking — in a
**69,984-byte** C/GTK application.

It uses the **WebKitGTK 4.1** engine already installed on the system. The engine
is the big part; Tern is the quiet little shell around it. No Electron, no
bundled Chromium, no runtime.

<p align="center">
  <img src="assets/screenshot.png" alt="Tern start page with the TERN wordmark, search, and a coral accent" width="100%">
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/features-dark.svg">
    <img src="assets/features-light.svg" alt="Tabs and spaces, split view, reader and ad blocking, 69,984 bytes" width="100%">
  </picture>
</p>

## Why Tern

A tern is a small seabird that crosses oceans. The name fits the architecture:
a tiny shell, a very large engine, and enough range for a full browsing session.

## Run

```bash
git clone https://github.com/Rythamo8055/tern-browser.git
cd tern-browser
./run.sh
```

`./run.sh` opens the Tern start page. Pass any start URL:

```bash
./run.sh https://example.com
```

Requires WebKitGTK 4.1 and GTK3. Build headers come from `./build.sh`
(Fedora 45 container); `./tests/run.sh` runs the full suite.

## Tests

| Smoke | Unit | E2E |
|:---:|:---:|:---:|
| **4** | **23** | **9** |

```bash
./tests/run.sh
```

Covers size/deps/startup, URL and search shortcuts, engines, history, settings
and space persistence, then the Tern start page, navigation, tabs, find,
sidebar, split view, Settings and graceful quit on an isolated Xvfb display.
See [`tests/README.md`](tests/README.md).

## Limits

- **The engine is shared.** `libwebkit2gtk-4.1.so.0` is about 97MB installed;
  the 69,984 bytes are this UI and logic.
- **Ads are best-effort.** WebKit request/cosmetic filters plus a YouTube
  player-response scriptlet. Not uBlock Origin; stitched video ads can remain.
- **Linux/GTK3 only.** No Chrome extensions, no macOS-only services.

<sub>Upgrading from 1MB WebView? Tern copies the old config, history and
bookmarks into `~/.config/tern` and `~/.local/share/tern` on first launch.</sub>

<div align="center">
<sub>Built by <a href="https://vishnuvardhanm.vercel.app">M Vishnu Vardhan / Rythamo</a></sub>
</div>
