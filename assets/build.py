#!/usr/bin/env python3
"""Generate the light/dark SVGs used by the README."""

from pathlib import Path

OUT = Path(__file__).parent
BINARY = OUT.parent / "tern"
SIZE = BINARY.stat().st_size if BINARY.exists() else 100_000
SIZE_TEXT = f"{SIZE:,} B"
FONT = "Inter, -apple-system, BlinkMacSystemFont, 'Segoe UI', Arial, sans-serif"

LIGHT = dict(
    bg="#f7f2e9", card="#fcf8f2", ink="#12171c", muted="#6e6a62",
    line="#ddd2c4", accent="#c24a20", soft="#efe4d6",
)
DARK = dict(
    bg="#0f1418", card="#151c21", ink="#f4efe6", muted="#9aa4ac",
    line="#263039", accent="#ff7a4d", soft="#1b232a",
)


def bird(stroke, beak, transform="", stroke_width="4.5"):
    return f'''<g transform="{transform}" fill="none" stroke="{stroke}" stroke-width="{stroke_width}" stroke-linecap="round" stroke-linejoin="round">
  <path d="M5 29c12 0 21-6 27-18 6 12 15 18 27 18"/>
  <path d="M32 11v25"/>
  <path d="M32 36l-8 8M32 36l8 8"/>
</g>
<path d="M32 11l4-8 4 8z" transform="{transform}" fill="{beak}"/>'''


def hero(p):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="380" viewBox="0 0 1200 380" role="img" aria-label="Tern — a sub-100KB browser shell for Linux">
<rect width="1200" height="380" fill="{p['bg']}"/>
<rect x="0" y="0" width="6" height="380" fill="{p['accent']}"/>
<text x="64" y="68" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2.6" fill="{p['muted']}">TERN / LINUX</text>
<text x="64" y="176" font-family="{FONT}" font-size="104" font-weight="700" letter-spacing="-5" fill="{p['ink']}">Tern</text>
<text x="64" y="224" font-family="{FONT}" font-size="28" font-weight="600" fill="{p['accent']}">Small bird. Big engine.</text>
<text x="64" y="258" font-family="{FONT}" font-size="17" fill="{p['muted']}">A sub-100KB browser shell. The engine is already on your system.</text>
<text x="64" y="282" font-family="{FONT}" font-size="17" fill="{p['muted']}">Tabs, spaces, split view, reader, ad blocking — no bundled Chromium.</text>
<line x1="64" y1="318" x2="1136" y2="318" stroke="{p['line']}" stroke-width="1"/>
<text x="64" y="348" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2" fill="{p['muted']}">WEBKITGTK 4.1   ·   GTK3   ·   C11   ·   {SIZE_TEXT}</text>
<g transform="translate(800,70)">
  <rect x="0" y="0" width="336" height="240" rx="16" fill="{p['card']}" stroke="{p['line']}"/>
  <rect x="0" y="0" width="336" height="34" rx="16" fill="{p['soft']}"/>
  <rect x="0" y="18" width="336" height="16" fill="{p['soft']}"/>
  <circle cx="18" cy="17" r="3.2" fill="{p['accent']}"/>
  <circle cx="30" cy="17" r="3.2" fill="{p['muted']}" opacity="0.45"/>
  <circle cx="42" cy="17" r="3.2" fill="{p['muted']}" opacity="0.25"/>
  <rect x="0" y="34" width="86" height="206" fill="{p['soft']}"/>
  <circle cx="18" cy="54" r="3" fill="{p['accent']}"/>
  <text x="27" y="58" font-family="{FONT}" font-size="7" font-weight="700" letter-spacing="1.5" fill="{p['muted']}">TERN</text>
  <rect x="12" y="72" width="62" height="18" rx="9" fill="{p['bg']}" stroke="{p['line']}"/>
  <circle cx="18" cy="108" r="3" fill="{p['accent']}" opacity="0.8"/>
  <rect x="25" y="105" width="30" height="5" rx="2.5" fill="{p['muted']}" opacity="0.45"/>
  <rect x="12" y="128" width="62" height="5" rx="2.5" fill="{p['muted']}" opacity="0.25"/>
  <rect x="12" y="142" width="48" height="5" rx="2.5" fill="{p['muted']}" opacity="0.2"/>
  <rect x="12" y="156" width="54" height="5" rx="2.5" fill="{p['muted']}" opacity="0.2"/>
  <g transform="translate(104,62)">
    {bird(p['ink'], p['accent'], "scale(0.5)", "5")}
    <text x="42" y="3" font-family="{FONT}" font-size="8" font-weight="700" letter-spacing="2" fill="{p['accent']}">TERN</text>
    <text x="0" y="46" font-family="{FONT}" font-size="22" font-weight="700" fill="{p['ink']}">Small bird.</text>
    <text x="0" y="70" font-family="{FONT}" font-size="22" font-weight="700" fill="{p['ink']}">Big engine.</text>
    <rect x="0" y="88" width="192" height="26" rx="8" fill="{p['bg']}" stroke="{p['line']}"/>
    <rect x="10" y="99" width="72" height="4" rx="2" fill="{p['muted']}" opacity="0.35"/>
    <rect x="0" y="124" width="54" height="18" rx="9" fill="{p['bg']}" stroke="{p['line']}"/>
    <rect x="60" y="124" width="54" height="18" rx="9" fill="{p['bg']}" stroke="{p['line']}"/>
    <rect x="120" y="124" width="54" height="18" rx="9" fill="{p['bg']}" stroke="{p['line']}"/>
    <text x="0" y="170" font-family="{FONT}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">WEBKITGTK 4.1  ·  LINUX</text>
  </g>
</g>
</svg>
'''


def features(p):
    items = [
        ("01", "Tabs + spaces", "Per-space tabs, pins and", "a quiet sidebar."),
        ("02", "Split view", "Two live pages, one click,", "side by side."),
        ("03", "Reader + block", "Reader, find, WebKit filters", "and YouTube ad pruning."),
        ("04", f"{SIZE:,} bytes", "The WebKitGTK engine stays", "outside the binary."),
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
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="260" viewBox="0 0 1200 260" role="img" aria-label="Tabs and spaces, split view, reader and ad blocking, {SIZE_TEXT}">
<rect width="1200" height="260" fill="{p['bg']}"/>
<text x="64" y="46" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2.6" fill="{p['muted']}">BUILT IN</text>
<line x1="64" y1="64" x2="1136" y2="64" stroke="{p['line']}" stroke-width="1"/>
<line x1="64" y1="64" x2="250" y2="64" stroke="{p['accent']}" stroke-width="2"/>
{''.join(chunks)}
</svg>
'''


def icon():
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 64 64" role="img" aria-label="Tern">
<rect width="64" height="64" rx="14" fill="#0f1418"/>
{bird("#f4efe6", "#ff7a4d", "translate(0,0)", "4.5")}
</svg>
'''


(OUT / "tern.svg").write_text(icon())
for name, palette in (("light", LIGHT), ("dark", DARK)):
    (OUT / f"hero-{name}.svg").write_text(hero(palette))
    (OUT / f"features-{name}.svg").write_text(features(palette))

print(f"wrote hero/feature SVGs for {SIZE_TEXT}")
