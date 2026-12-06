#!/usr/bin/env python3
"""Generate the light/dark SVGs used by the README."""

from pathlib import Path

OUT = Path(__file__).parent
FONT = "Inter, -apple-system, BlinkMacSystemFont, 'Segoe UI', Arial, sans-serif"

LIGHT = dict(
    bg="#f6f0e7", card="#fbf7f1", ink="#17171b", muted="#6f685f",
    line="#ded3c6", accent="#e0246f", soft="#efe5d9",
)
DARK = dict(
    bg="#111114", card="#18181d", ink="#f4efe8", muted="#9b938a",
    line="#2b2b33", accent="#ff5c9d", soft="#222228",
)


def hero(p):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="380" viewBox="0 0 1200 380" role="img" aria-label="1MB WebView — a 65KB browser shell for Linux">
<rect width="1200" height="380" fill="{p['bg']}"/>
<rect x="0" y="0" width="6" height="380" fill="{p['accent']}"/>
<text x="64" y="68" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2.6" fill="{p['muted']}">RYTHAMO / LINUX</text>
<text x="64" y="176" font-family="{FONT}" font-size="76" font-weight="700" letter-spacing="-2.4" fill="{p['ink']}">1MB WebView</text>
<text x="64" y="232" font-family="{FONT}" font-size="22" fill="{p['muted']}">A 65KB browser shell. The engine is already on your system.</text>
<text x="64" y="264" font-family="{FONT}" font-size="17" fill="{p['muted']}">Tabs, spaces, split view, reader, ad blocking — no bundled Chromium.</text>
<line x1="64" y1="304" x2="1136" y2="304" stroke="{p['line']}" stroke-width="1"/>
<text x="64" y="336" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2" fill="{p['muted']}">WEBKITGTK 4.1   ·   GTK3   ·   C11   ·   65,720 B</text>
<g transform="translate(824,78)">
  <rect x="0" y="0" width="312" height="224" rx="16" fill="{p['card']}" stroke="{p['line']}"/>
  <rect x="0" y="0" width="312" height="30" rx="16" fill="{p['soft']}"/>
  <rect x="0" y="16" width="312" height="14" fill="{p['soft']}"/>
  <circle cx="18" cy="15" r="3.2" fill="{p['accent']}"/>
  <circle cx="30" cy="15" r="3.2" fill="{p['muted']}" opacity="0.45"/>
  <circle cx="42" cy="15" r="3.2" fill="{p['muted']}" opacity="0.25"/>
  <rect x="0" y="30" width="78" height="194" fill="{p['soft']}"/>
  <rect x="14" y="48" width="50" height="8" rx="4" fill="{p['accent']}" opacity="0.85"/>
  <rect x="14" y="70" width="46" height="6" rx="3" fill="{p['muted']}" opacity="0.35"/>
  <rect x="14" y="86" width="38" height="6" rx="3" fill="{p['muted']}" opacity="0.25"/>
  <rect x="14" y="102" width="44" height="6" rx="3" fill="{p['muted']}" opacity="0.25"/>
  <rect x="96" y="50" width="196" height="10" rx="5" fill="{p['muted']}" opacity="0.22"/>
  <rect x="96" y="72" width="144" height="8" rx="4" fill="{p['muted']}" opacity="0.16"/>
  <rect x="96" y="88" width="172" height="8" rx="4" fill="{p['muted']}" opacity="0.12"/>
  <rect x="96" y="122" width="88" height="74" rx="8" fill="{p['bg']}" stroke="{p['line']}"/>
  <rect x="194" y="122" width="98" height="74" rx="8" fill="{p['bg']}" stroke="{p['line']}"/>
  <path d="M96 214 H292" stroke="{p['line']}" stroke-width="1"/>
</g>
</svg>
'''


def features(p):
    items = [
        ("01", "Tabs + spaces", "Per-space tabs, pins and", "a quiet sidebar."),
        ("02", "Split view", "Two live pages, one click,", "side by side."),
        ("03", "Reader + block", "Reader, find, WebKit filters", "and YouTube ad pruning."),
        ("04", "65,720 bytes", "The WebKitGTK engine stays", "outside the binary."),
    ]
    chunks = []
    for i, (num, title, line1, line2) in enumerate(items):
        x = 64 + i * 276
        chunks.append(
            f'<text x="{x}" y="112" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2" fill="{p["accent"]}">{num}</text>'
            f'<text x="{x}" y="150" font-family="{FONT}" font-size="24" font-weight="700" fill="{p["ink"]}">{title}</text>'
            f'<text x="{x}" y="180" font-family="{FONT}" font-size="14" fill="{p["muted"]}">{line1}</text>'
            f'<text x="{x}" y="200" font-family="{FONT}" font-size="14" fill="{p["muted"]}">{line2}</text>'
        )
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="260" viewBox="0 0 1200 260" role="img" aria-label="Tabs and spaces, split view, reader and ad blocking, 65,720 bytes">
<rect width="1200" height="260" fill="{p['bg']}"/>
<text x="64" y="46" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2.6" fill="{p['muted']}">BUILT IN</text>
<line x1="64" y1="64" x2="1136" y2="64" stroke="{p['line']}" stroke-width="1"/>
<line x1="64" y1="64" x2="250" y2="64" stroke="{p['accent']}" stroke-width="2"/>
{''.join(chunks)}
</svg>
'''


for name, palette in (("light", LIGHT), ("dark", DARK)):
    (OUT / f"hero-{name}.svg").write_text(hero(palette))
    (OUT / f"features-{name}.svg").write_text(features(palette))

print("wrote hero/feature SVGs")
