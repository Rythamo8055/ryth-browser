<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/hero-dark.svg">
  <img src="assets/hero-light.svg" alt="1MB WebView — a 65KB browser shell for Linux" width="100%">
</picture>

<sub>
<a href="https://github.com/Rythamo8055/1mb-webview">Repository</a>
&nbsp;·&nbsp;
<a href="https://github.com/Rythamo8055/1mb-webview/releases/tag/v1.0.0">Release</a>
&nbsp;·&nbsp;
<a href="tests/README.md">Tests</a>
&nbsp;·&nbsp;
<a href="https://webkitgtk.org/">WebKitGTK</a>
</sub>

</div>

## What it is

A compact browser shell for Linux. Tabs, spaces, split view, reader mode, find,
history, bookmarks, downloads, private tabs and ad blocking — in a
**65,720-byte** C/GTK application.

It uses the **WebKitGTK 4.1** engine already installed on the system, so the
engine stays out of the binary. No Electron, no bundled Chromium, no runtime.

<p align="center">
  <img src="assets/screenshot.png" alt="1MB WebView with sidebar tabs, slim address bar and start page" width="100%">
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/features-dark.svg">
    <img src="assets/features-light.svg" alt="Tabs and spaces, split view, reader and ad blocking, 65,720 bytes" width="100%">
  </picture>
</p>

## Run

```bash
git clone https://github.com/Rythamo8055/1mb-webview.git
cd 1mb-webview
./run.sh
```

`./run.sh` opens YouTube. Pass any start page:

```bash
./run.sh https://example.com
```

Requires WebKitGTK 4.1 and GTK3. The build headers come from `./build.sh`
(Fedora 45 container).

## Tests

| Smoke | Unit | E2E |
|:---:|:---:|:---:|
| **4** | **21** | **8** |

```bash
./tests/run.sh
```

Covers size/deps/startup, URL and search shortcuts, engines, history, settings
and space persistence, then navigation, tabs, find, sidebar, split view,
Settings and graceful quit on an isolated Xvfb display. See
[`tests/README.md`](tests/README.md).

## Limits

- **The engine is shared.** `libwebkit2gtk-4.1.so.0` is ~97MB installed; the
  65KB is this UI and logic.
- **Ads are best-effort.** WebKit request/cosmetic filters plus a YouTube
  player-response scriptlet. Not uBlock Origin; stitched video ads can remain.
- **Linux/GTK3 only.** No Chrome extensions, no macOS-only services.

<div align="center">
<sub>Built by <a href="https://vishnuvardhanm.vercel.app">M Vishnu Vardhan / Rythamo</a></sub>
</div>
