#!/usr/bin/env python3
"""Generate the light/dark SVGs used by the README."""

from pathlib import Path

OUT = Path(__file__).parent
BINARY = OUT.parent / "tern"
SIZE = BINARY.stat().st_size if BINARY.exists() else 69_984
SIZE_TEXT = f"{SIZE:,} B"
BUDGET = 100_000
HEADROOM = BUDGET - SIZE
PCT = f"{SIZE / BUDGET * 100:.2f}%"
MAIN = OUT.parent / "main.c"
TEST_FILES = [
    OUT.parent / "tests" / "test_unit.c",
    OUT.parent / "tests" / "e2e.sh",
    OUT.parent / "tests" / "smoke.sh",
    OUT.parent / "tests" / "run.sh",
]
C_LINES = len(MAIN.read_text().splitlines()) if MAIN.exists() else 2_476
TEST_LINES = sum(len(p.read_text().splitlines()) for p in TEST_FILES if p.exists())
FONT = "Inter, -apple-system, BlinkMacSystemFont, 'Segoe UI', Arial, sans-serif"
MONO = "ui-monospace, SFMono-Regular, Menlo, Consolas, 'Liberation Mono', monospace"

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
    style = """
    .trail{stroke-dasharray:2 9;animation:trail 3.2s linear infinite}
    .spark{animation:spark 2.8s ease-in-out infinite}
    @keyframes trail{to{stroke-dashoffset:-44}}
    @keyframes spark{0%,100%{opacity:.55}50%{opacity:1}}
    @media (prefers-reduced-motion:reduce){.trail,.spark{animation:none}}
    """
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="380" viewBox="0 0 1200 380" role="img" aria-label="Tern Browser — a sub-100KB browser shell for Linux">
<style>{style}</style>
<defs>
  <linearGradient id="word-shimmer" x1="0" y1="0" x2="1" y2="0">
    <stop offset="0" stop-color="{p['accent']}" stop-opacity="0"/>
    <stop offset=".5" stop-color="{p['accent']}" stop-opacity=".9"/>
    <stop offset="1" stop-color="{p['accent']}" stop-opacity="0"/>
    <animateTransform attributeName="gradientTransform" type="translate" values="-1 0;1 0" dur="5.5s" repeatCount="indefinite"/>
  </linearGradient>
</defs>
<rect width="1200" height="380" fill="{p['bg']}"/>
<rect x="0" y="0" width="6" height="380" fill="{p['accent']}"/>
<text x="64" y="68" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2.6" fill="{p['muted']}">TERN BROWSER / LINUX</text>
<text x="64" y="168" font-family="{FONT}" font-size="82" font-weight="700" letter-spacing="-3.5" fill="{p['ink']}">Tern <tspan fill="{p['accent']}">Browser</tspan></text>
<text x="64" y="168" font-family="{FONT}" font-size="82" font-weight="700" letter-spacing="-3.5" fill="url(#word-shimmer)" opacity=".65">Tern Browser</text>
<path class="trail" d="M64 194 C 112 182, 152 206, 200 194 S 288 182, 336 194 S 424 206, 472 194 S 560 182, 608 194 S 660 206, 700 194" fill="none" stroke="{p['accent']}" stroke-width="2" stroke-linecap="round"/>
<circle class="spark" cx="700" cy="194" r="3.2" fill="{p['accent']}"/>
<text x="64" y="230" font-family="{FONT}" font-size="28" font-weight="600" fill="{p['accent']}">Small bird. Big engine.</text>
<text x="64" y="264" font-family="{FONT}" font-size="17" fill="{p['muted']}">A sub-100KB browser shell. The engine is already on your system.</text>
<text x="64" y="288" font-family="{FONT}" font-size="17" fill="{p['muted']}">Tabs, spaces, split view, reader, ad blocking — no bundled Chromium.</text>
<line x1="64" y1="316" x2="1136" y2="316" stroke="{p['line']}" stroke-width="1"/>
<text x="64" y="346" font-family="{FONT}" font-size="11" font-weight="700" letter-spacing="2" fill="{p['muted']}">WEBKITGTK 4.1   ·   GTK3   ·   C11   ·   {SIZE_TEXT}</text>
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


def section(p, num, title):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="52" viewBox="0 0 1000 52" role="img" aria-label="{num} — {title}">
<text x="0" y="14" font-family="{MONO}" font-size="10" font-weight="700" letter-spacing="2.4" fill="{p['accent']}">{num}</text>
<text x="38" y="14" font-family="{MONO}" font-size="10" font-weight="700" letter-spacing="2.4" fill="{p['ink']}">{title}</text>
<text x="1000" y="14" text-anchor="end" font-family="{MONO}" font-size="9" letter-spacing="2.2" fill="{p['muted']}">TERN BROWSER / LINUX</text>
<path d="M0 32 C 64 29, 128 35, 192 32 S 320 29, 384 32 S 512 35, 576 32 S 704 29, 768 32 S 896 35, 960 32 S 992 29, 1000 32" fill="none" stroke="{p['line']}" stroke-width="1"/>
<path d="M0 32 C 28 29, 56 35, 84 32 S 104 29, 112 32" fill="none" stroke="{p['accent']}" stroke-width="2"/>
</svg>
'''


def shell(p):
    style = """
    .draw{opacity:1;animation:soft 1.8s ease backwards}
    .d1{animation-delay:.05s}.d2{animation-delay:.35s}.d3{animation-delay:.6s}
    .fade{opacity:1;animation:fade .55s ease backwards}
    .f1{animation-delay:.7s}.f2{animation-delay:.9s}.f3{animation-delay:1.1s}
    .ping{animation:ping 2.4s ease-out infinite;transform-origin:909px 72px}
    @keyframes soft{from{opacity:.72}to{opacity:1}}
    @keyframes fade{from{opacity:.72}to{opacity:1}}
    @keyframes ping{0%{transform:scale(.5);opacity:.7}80%,100%{transform:scale(2.6);opacity:0}}
    @media (prefers-reduced-motion:reduce){.draw{animation:none;stroke-dashoffset:0}.fade{animation:none;opacity:1}.ping{animation:none;opacity:0}}
    """
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="392" viewBox="0 0 1000 392" role="img" aria-label="Tern feature map: vertical tabs, spaces, split view, reader mode and ad blocking">
<style>{style}</style>
<g transform="translate(0,12)">
<text x="0" y="16" font-family="{MONO}" font-size="10" font-weight="700" letter-spacing="2.6" fill="{p['muted']}">FEATURE MAP</text>
<text x="1000" y="16" text-anchor="end" font-family="{MONO}" font-size="9" letter-spacing="2" fill="{p['muted']}">FIG. 01</text>

<rect x="24" y="50" width="952" height="290" rx="16" fill="none" stroke="{p['line']}" class="draw d1"/>
<line x1="24" y1="88" x2="976" y2="88" stroke="{p['line']}" class="draw d1"/>
<circle cx="44" cy="68" r="3" fill="{p['accent']}"/>
<circle cx="58" cy="68" r="3" fill="{p['muted']}" opacity=".45"/>
<circle cx="72" cy="68" r="3" fill="{p['muted']}" opacity=".25"/>
<rect x="96" y="60" width="780" height="26" rx="13" fill="none" stroke="{p['line']}"/>
<text x="112" y="77" font-family="{MONO}" font-size="8.5" letter-spacing=".5" fill="{p['muted']}">Search or enter address</text>
<rect x="894" y="58" width="30" height="28" rx="8" fill="none" stroke="{p['line']}"/>
<path d="M909 65l8 3v7c0 5-4 8-8 10-4-2-8-5-8-10v-7l8-3z" fill="none" stroke="{p['accent']}" stroke-width="1.4"/>
<circle class="ping" cx="909" cy="72" r="6" fill="none" stroke="{p['accent']}" stroke-width="1"/>

<line x1="220" y1="88" x2="220" y2="340" stroke="{p['line']}" class="draw d2"/>
<circle cx="44" cy="110" r="3" fill="{p['accent']}"/>
<text x="53" y="114" font-family="{MONO}" font-size="8" font-weight="700" letter-spacing="1.8" fill="{p['muted']}">TERN</text>
<rect x="40" y="124" width="160" height="22" rx="11" fill="none" stroke="{p['line']}"/>
<circle cx="51" cy="135" r="3" fill="none" stroke="{p['muted']}" stroke-width="1.2"/>
<line x1="53" y1="137" x2="58" y2="142" stroke="{p['muted']}" stroke-width="1.2"/>
<text x="68" y="139" font-family="{MONO}" font-size="8.5" fill="{p['muted']}">Search</text>

<circle cx="46" cy="162" r="3" fill="{p['accent']}"/>
<text x="56" y="166" font-family="{FONT}" font-size="10" font-weight="700" fill="{p['ink']}">Personal</text>
<path d="M184 162l4 4 4-4" fill="none" stroke="{p['muted']}" stroke-width="1.2"/>

<g class="fade f2">
  <rect x="36" y="180" width="168" height="30" rx="6" fill="{p['soft']}"/>
  <circle cx="52" cy="195" r="8" fill="{p['accent']}" opacity=".22"/>
  <text x="49" y="198" font-family="{MONO}" font-size="8" font-weight="700" fill="{p['accent']}">T</text>
  <rect x="66" y="190" width="86" height="5" rx="2.5" fill="{p['ink']}" opacity=".55"/>
  <rect x="66" y="200" width="52" height="4" rx="2" fill="{p['muted']}" opacity=".35"/>
  <circle cx="52" cy="224" r="7" fill="none" stroke="{p['line']}"/>
  <rect x="66" y="219" width="70" height="4" rx="2" fill="{p['muted']}" opacity=".35"/>
  <rect x="66" y="228" width="42" height="3" rx="1.5" fill="{p['muted']}" opacity=".22"/>
  <circle cx="52" cy="252" r="7" fill="none" stroke="{p['line']}"/>
  <rect x="66" y="247" width="58" height="4" rx="2" fill="{p['muted']}" opacity=".35"/>
  <rect x="66" y="256" width="35" height="3" rx="1.5" fill="{p['muted']}" opacity=".22"/>
</g>
<line x1="40" y1="300" x2="200" y2="300" stroke="{p['line']}" opacity=".5"/>
<g class="fade f3">
  <circle cx="52" cy="318" r="4" fill="none" stroke="{p['muted']}" stroke-width="1.2"/>
  <circle cx="84" cy="318" r="4" fill="none" stroke="{p['muted']}" stroke-width="1.2"/>
  <circle cx="116" cy="318" r="4" fill="none" stroke="{p['muted']}" stroke-width="1.2"/>
  <circle cx="148" cy="318" r="4" fill="none" stroke="{p['muted']}" stroke-width="1.2"/>
</g>

<text x="240" y="112" font-family="{MONO}" font-size="8.5" font-weight="700" letter-spacing="2" fill="{p['accent']}">READER</text>
<g class="fade f2">
  <rect x="240" y="132" width="250" height="12" rx="6" fill="{p['ink']}" opacity=".82"/>
  <rect x="240" y="154" width="190" height="12" rx="6" fill="{p['ink']}" opacity=".82"/>
  <rect x="240" y="184" width="330" height="5" rx="2.5" fill="{p['muted']}" opacity=".32"/>
  <rect x="240" y="198" width="300" height="5" rx="2.5" fill="{p['muted']}" opacity=".32"/>
  <rect x="240" y="212" width="318" height="5" rx="2.5" fill="{p['muted']}" opacity=".32"/>
  <rect x="240" y="226" width="260" height="5" rx="2.5" fill="{p['muted']}" opacity=".32"/>
  <rect x="240" y="248" width="330" height="5" rx="2.5" fill="{p['muted']}" opacity=".2"/>
  <rect x="240" y="262" width="280" height="5" rx="2.5" fill="{p['muted']}" opacity=".2"/>
  <rect x="240" y="276" width="310" height="5" rx="2.5" fill="{p['muted']}" opacity=".2"/>
</g>

<line x1="608" y1="88" x2="608" y2="340" stroke="{p['line']}" class="draw d3"/>
<text x="628" y="112" font-family="{MONO}" font-size="8.5" font-weight="700" letter-spacing="2" fill="{p['accent']}">SPLIT VIEW</text>
<g class="fade f3">
  <rect x="628" y="132" width="300" height="104" rx="8" fill="none" stroke="{p['line']}"/>
  <rect x="644" y="148" width="172" height="7" rx="3.5" fill="{p['ink']}" opacity=".5"/>
  <rect x="644" y="164" width="248" height="4" rx="2" fill="{p['muted']}" opacity=".3"/>
  <rect x="644" y="174" width="220" height="4" rx="2" fill="{p['muted']}" opacity=".3"/>
  <rect x="644" y="184" width="236" height="4" rx="2" fill="{p['muted']}" opacity=".3"/>
  <rect x="644" y="200" width="140" height="20" rx="10" fill="none" stroke="{p['line']}"/>
  <rect x="628" y="252" width="300" height="56" rx="8" fill="none" stroke="{p['line']}"/>
  <path d="M648 266l8 3v7c0 5-4 8-8 10-4-2-8-5-8-10v-7l8-3z" fill="none" stroke="{p['accent']}" stroke-width="1.4"/>
  <text x="670" y="276" font-family="{MONO}" font-size="8.5" font-weight="700" letter-spacing="1.8" fill="{p['ink']}">AD BLOCK</text>
  <text x="670" y="290" font-family="{MONO}" font-size="8" fill="{p['muted']}">requests · cosmetics · YouTube</text>
</g>

<text x="40" y="368" font-family="{MONO}" font-size="8" letter-spacing="1.6" fill="{p['muted']}">VERTICAL TABS · SPACES</text>
<text x="628" y="368" font-family="{MONO}" font-size="8" letter-spacing="1.6" fill="{p['muted']}">SPLIT VIEW · SHIELD</text>
<text x="976" y="368" text-anchor="end" font-family="{MONO}" font-size="8" letter-spacing="1.6" fill="{p['muted']}">FIG. 01</text>
</g>
</svg>
'''


def telemetry(p):
    style = """
    .bar{animation:pulse 2.6s ease-in-out .3s infinite alternate}
    .vbar{animation:pulse 2.6s ease-in-out infinite alternate}
    .v1{animation-delay:.45s}.v2{animation-delay:.6s}.v3{animation-delay:.75s}
    .rise{opacity:1;animation:rise .8s ease backwards}
    .r1{animation-delay:.55s}.r2{animation-delay:.7s}.r3{animation-delay:.85s}.r4{animation-delay:1s}
    .flow{stroke-dasharray:2 10;animation:flow 2.4s linear infinite}
    @keyframes pulse{from{opacity:.88}to{opacity:1}}
    @keyframes rise{from{opacity:.8;transform:translateY(3px)}to{opacity:1;transform:translateY(0)}}
    @keyframes flow{to{stroke-dashoffset:-24}}
    @media (prefers-reduced-motion:reduce){.bar,.vbar,.rise,.flow{animation:none}.rise{opacity:1}}
    """
    fill_w = round(280 * SIZE / BUDGET, 1)
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="342" viewBox="0 0 1000 342" role="img" aria-label="Tern telemetry: {SIZE_TEXT} binary size, 36 tests, {C_LINES:,} lines of C, zero bundled engines">
<style>{style}</style>
<g transform="translate(0,12)">
<text x="48" y="28" font-family="{MONO}" font-size="10" font-weight="700" letter-spacing="2.8" fill="{p['muted']}">TELEMETRY — SMALL ON PURPOSE</text>
<text x="952" y="28" text-anchor="end" font-family="{MONO}" font-size="9" letter-spacing="2" fill="{p['muted']}">FIG. 02</text>
<line x1="48" y1="40" x2="952" y2="40" stroke="{p['line']}"/>

<line x1="360" y1="64" x2="360" y2="300" stroke="{p['line']}" opacity=".4"/>
<line x1="688" y1="64" x2="688" y2="300" stroke="{p['line']}" opacity=".4"/>

<text x="48" y="82" font-family="{MONO}" font-size="9" letter-spacing="2.2" fill="{p['muted']}">SIZE BUDGET</text>
<text x="48" y="126" font-family="{MONO}" font-size="36" font-weight="700" fill="{p['ink']}">{SIZE:,} <tspan font-size="13" fill="{p['muted']}">B</tspan></text>
<text x="48" y="146" font-family="{MONO}" font-size="9" letter-spacing="1.4" fill="{p['muted']}">OF 100,000 B</text>
<rect x="48" y="162" width="280" height="8" rx="4" fill="{p['line']}" opacity=".55"/>
<rect class="bar" x="48" y="162" width="{fill_w}" height="8" rx="4" fill="{p['accent']}"/>
<circle cx="{48 + fill_w:.1f}" cy="166" r="4" fill="{p['accent']}"/>
<text x="48" y="190" font-family="{MONO}" font-size="9" letter-spacing="1.3" fill="{p['accent']}">{PCT} USED</text>
<text x="328" y="190" text-anchor="end" font-family="{MONO}" font-size="9" letter-spacing="1.3" fill="{p['muted']}">{HEADROOM:,} B HEADROOM</text>
<text x="48" y="220" font-family="{MONO}" font-size="8.5" letter-spacing="1.4" fill="{p['muted']}">STRIPPED · -Os · LTO · NO BUNDLED ENGINE</text>

<text x="392" y="82" font-family="{MONO}" font-size="9" letter-spacing="2.2" fill="{p['muted']}">TEST SUITE</text>
<text x="656" y="82" text-anchor="end" font-family="{MONO}" font-size="9" letter-spacing="1.8" fill="{p['accent']}">36 PASSING</text>
<line x1="392" y1="110" x2="656" y2="110" stroke="{p['line']}" opacity=".18"/>
<line x1="392" y1="160" x2="656" y2="160" stroke="{p['line']}" opacity=".18"/>
<line x1="392" y1="210" x2="656" y2="210" stroke="{p['line']}" opacity=".18"/>
<line x1="392" y1="260" x2="656" y2="260" stroke="{p['line']}" opacity=".5"/>
<rect class="vbar v1" x="400" y="234" width="36" height="26" rx="3" fill="{p['muted']}" opacity=".62"/>
<rect class="vbar v2" x="470" y="110" width="36" height="150" rx="3" fill="{p['accent']}"/>
<rect class="vbar v3" x="540" y="201" width="36" height="59" rx="3" fill="{p['ink']}" opacity=".82"/>
<text x="408" y="226" text-anchor="middle" font-family="{MONO}" font-size="8" fill="{p['muted']}">4</text>
<text x="488" y="102" text-anchor="middle" font-family="{MONO}" font-size="8" fill="{p['accent']}">23</text>
<text x="558" y="193" text-anchor="middle" font-family="{MONO}" font-size="8" fill="{p['ink']}">9</text>
<text x="418" y="282" text-anchor="middle" font-family="{MONO}" font-size="8" letter-spacing="1.2" fill="{p['muted']}">SMOKE</text>
<text x="488" y="282" text-anchor="middle" font-family="{MONO}" font-size="8" letter-spacing="1.2" fill="{p['muted']}">UNIT</text>
<text x="558" y="282" text-anchor="middle" font-family="{MONO}" font-size="8" letter-spacing="1.2" fill="{p['muted']}">E2E</text>

<text x="720" y="82" font-family="{MONO}" font-size="9" letter-spacing="2.2" fill="{p['muted']}">FOOTPRINT</text>
<g class="rise r1"><text x="720" y="126" font-family="{MONO}" font-size="32" font-weight="700" fill="{p['ink']}">{C_LINES:,}</text><text x="720" y="146" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">LINES OF C</text></g>
<g class="rise r2"><text x="860" y="126" font-family="{MONO}" font-size="32" font-weight="700" fill="{p['accent']}">0</text><text x="860" y="146" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">BUNDLED ENGINES</text></g>
<g class="rise r3"><text x="720" y="206" font-family="{MONO}" font-size="32" font-weight="700" fill="{p['ink']}">1</text><text x="720" y="226" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">SHARED ENGINE</text></g>
<g class="rise r4"><text x="860" y="206" font-family="{MONO}" font-size="32" font-weight="700" fill="{p['ink']}">36</text><text x="860" y="226" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">TESTS PASSING</text></g>

<line x1="48" y1="292" x2="952" y2="292" stroke="{p['accent']}" stroke-width="1" stroke-dasharray="2 10" opacity=".5" class="flow"/>
<line x1="48" y1="300" x2="952" y2="300" stroke="{p['line']}"/>
<text x="48" y="318" font-family="{MONO}" font-size="8" letter-spacing="1.2" fill="{p['muted']}">MEASURED FROM THE STRIPPED BINARY · TEST COUNTS FROM ./tests/run.sh</text>
<text x="952" y="318" text-anchor="end" font-family="{MONO}" font-size="8" letter-spacing="1.2" fill="{p['muted']}">{TEST_LINES:,} LINES OF TESTS</text>
</g>
</svg>
'''


def engine(p):
    style = """
    .draw{opacity:1;animation:soft 1.8s ease backwards}
    .d1{animation-delay:.05s}.d2{animation-delay:.35s}
    .flow{stroke-dasharray:7 7;animation:flow 1.7s linear infinite}
    .fade{opacity:1;animation:fade .6s ease .7s backwards}
    @keyframes soft{from{opacity:.72}to{opacity:1}}
    @keyframes flow{to{stroke-dashoffset:-28}}
    @keyframes fade{from{opacity:.72}to{opacity:1}}
    @media (prefers-reduced-motion:reduce){.draw{animation:none;stroke-dashoffset:0}.flow{animation:none}.fade{animation:none;opacity:1}}
    """
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="312" viewBox="0 0 1000 312" role="img" aria-label="Tern architecture: a 69,984-byte shell on the shared WebKitGTK 4.1 engine, with no Chromium and no Electron">
<style>{style}</style>
<g transform="translate(0,12)">
<text x="0" y="16" font-family="{MONO}" font-size="10" font-weight="700" letter-spacing="2.6" fill="{p['muted']}">SYSTEM MAP</text>
<text x="1000" y="16" text-anchor="end" font-family="{MONO}" font-size="9" letter-spacing="2" fill="{p['muted']}">FIG. 03</text>

<rect x="48" y="94" width="220" height="112" rx="14" fill="{p['soft']}" stroke="{p['accent']}" class="draw d1"/>
<text x="72" y="124" font-family="{FONT}" font-size="22" font-weight="700" fill="{p['ink']}">Tern</text>
<text x="72" y="152" font-family="{MONO}" font-size="13" fill="{p['accent']}">69,984 B</text>
<text x="72" y="174" font-family="{MONO}" font-size="8.5" letter-spacing="1.2" fill="{p['muted']}">C11 · GTK3 · UI</text>

<path d="M268 150 C 340 150, 420 150, 520 150" fill="none" stroke="{p['line']}" stroke-width="1"/>
<path d="M268 150 C 340 150, 420 150, 520 150" fill="none" stroke="{p['accent']}" stroke-width="2" class="flow"/>
<text x="394" y="134" text-anchor="middle" font-family="{MONO}" font-size="8" letter-spacing="1.6" fill="{p['muted']}">HTML · CSS · JS</text>
<text x="394" y="170" text-anchor="middle" font-family="{MONO}" font-size="8" letter-spacing="1.6" fill="{p['muted']}">system runtime</text>

<rect x="540" y="64" width="412" height="172" rx="86" fill="none" stroke="{p['line']}" class="draw d2"/>
<circle cx="746" cy="150" r="78" fill="none" stroke="{p['line']}" opacity=".45"/>
<circle cx="746" cy="150" r="54" fill="none" stroke="{p['line']}" opacity=".3"/>
<text x="746" y="146" text-anchor="middle" font-family="{MONO}" font-size="13" font-weight="700" letter-spacing="1.4" fill="{p['ink']}">WEBKITGTK 4.1</text>
<text x="746" y="168" text-anchor="middle" font-family="{MONO}" font-size="8" letter-spacing="1.2" fill="{p['muted']}">SHARED ENGINE · ~97 MB</text>

<g class="fade">
  <text x="48" y="250" font-family="{MONO}" font-size="9" letter-spacing="1.8" fill="{p['accent']}">0 B BUNDLED</text>
  <text x="48" y="266" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">NO CHROMIUM · NO ELECTRON</text>
  <text x="540" y="266" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">ONE ENGINE, ALREADY ON YOUR SYSTEM</text>
</g>
</g>
</svg>
'''


def footer(p):
    wave = "M0 70 C 50 58, 90 82, 140 70 S 240 58, 290 70 S 390 82, 440 70 S 540 58, 590 70 S 690 82, 740 70 S 840 58, 890 70 S 960 82, 1000 70"
    style = """
    .flow{stroke-dasharray:2 9;animation:flow 4.5s linear infinite}
    @keyframes flow{to{stroke-dashoffset:-44}}
    @media (prefers-reduced-motion:reduce){.flow{animation:none}}
    """
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="150" viewBox="0 0 1000 150" role="img" aria-label="Tern Browser — small bird, big engine. A sub-100KB Linux browser shell.">
<style>{style}</style>
<g transform="translate(0,10)">
<text x="16" y="16" font-family="{MONO}" font-size="10" font-weight="700" letter-spacing="2.4" fill="{p['muted']}">TERN BROWSER</text>
<text x="984" y="16" text-anchor="end" font-family="{MONO}" font-size="9" letter-spacing="2" fill="{p['muted']}">SMALL BIRD · BIG ENGINE</text>
<path d="{wave}" fill="none" stroke="{p['line']}" stroke-width="1"/>
<path class="flow" d="{wave}" fill="none" stroke="{p['accent']}" stroke-width="1.5"/>
<circle cx="990" cy="70" r="3" fill="{p['accent']}"/>
<text x="16" y="122" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">LINUX · GTK3 · C11</text>
<text x="984" y="122" text-anchor="end" font-family="{MONO}" font-size="8" letter-spacing="1.4" fill="{p['muted']}">WEBKITGTK 4.1 · 69,984 B</text>
</g>
</svg>
'''


def social():
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="640" viewBox="0 0 1280 640" role="img" aria-label="Tern Browser — a sub-100KB Linux browser shell on WebKitGTK">
<rect width="1280" height="640" fill="#0f1418"/>
<rect x="0" y="0" width="8" height="640" fill="#ff7a4d"/>
<text x="80" y="100" font-family="{MONO}" font-size="13" font-weight="700" letter-spacing="4" fill="#9aa4ac">TERN BROWSER / LINUX</text>
<text x="76" y="280" font-family="{FONT}" font-size="160" font-weight="700" letter-spacing="-7" fill="#f4efe6">Tern</text>
<text x="80" y="340" font-family="{FONT}" font-size="38" font-weight="600" fill="#ff7a4d">Small bird. Big engine.</text>
<text x="80" y="392" font-family="{FONT}" font-size="20" fill="#9aa4ac">A sub-100KB browser shell on the system WebKitGTK engine.</text>
<line x1="80" y1="440" x2="720" y2="440" stroke="#263039"/>
<text x="80" y="482" font-family="{MONO}" font-size="20" font-weight="700" fill="#f4efe6">69,984 <tspan font-size="11" fill="#9aa4ac">B</tspan></text>
<text x="80" y="500" font-family="{MONO}" font-size="9" letter-spacing="1.6" fill="#9aa4ac">STRIPPED BINARY</text>
<text x="250" y="482" font-family="{MONO}" font-size="20" font-weight="700" fill="#f4efe6">36 <tspan font-size="11" fill="#9aa4ac">TESTS</tspan></text>
<text x="250" y="500" font-family="{MONO}" font-size="9" letter-spacing="1.6" fill="#9aa4ac">4 SMOKE · 23 UNIT · 9 E2E</text>
<text x="470" y="482" font-family="{MONO}" font-size="20" font-weight="700" fill="#ff7a4d">0 <tspan font-size="11" fill="#9aa4ac">BUNDLED</tspan></text>
<text x="470" y="500" font-family="{MONO}" font-size="9" letter-spacing="1.6" fill="#9aa4ac">NO CHROMIUM · NO ELECTRON</text>
<circle cx="1000" cy="320" r="220" fill="none" stroke="#263039"/>
<circle cx="1000" cy="320" r="176" fill="none" stroke="#263039" opacity=".55"/>
{bird("#f4efe6", "#ff7a4d", "translate(824,184) scale(5.5)", "4.5")}
<text x="80" y="580" font-family="{MONO}" font-size="10" letter-spacing="2.4" fill="#9aa4ac">WEBKITGTK 4.1 · GTK3 · C11 · LINUX</text>
</svg>
'''


def icon():
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 64 64" role="img" aria-label="Tern">
<rect width="64" height="64" rx="14" fill="#0f1418"/>
{bird("#f4efe6", "#ff7a4d", "translate(0,0)", "4.5")}
</svg>
'''


(OUT / "tern.svg").write_text(icon())
(OUT / "social-preview.svg").write_text(social())
sections = [
    ("shell", "01", "THE SHELL"),
    ("telemetry", "02", "TELEMETRY"),
    ("engine", "03", "THE ENGINE"),
    ("flight", "04", "THE FLIGHT PATH"),
]
for name, palette in (("light", LIGHT), ("dark", DARK)):
    (OUT / f"hero-{name}.svg").write_text(hero(palette))
    (OUT / f"features-{name}.svg").write_text(features(palette))
    (OUT / f"shell-{name}.svg").write_text(shell(palette))
    (OUT / f"telemetry-{name}.svg").write_text(telemetry(palette))
    (OUT / f"engine-{name}.svg").write_text(engine(palette))
    (OUT / f"footer-{name}.svg").write_text(footer(palette))
    for slug, num, title in sections:
        (OUT / f"section-{slug}-{name}.svg").write_text(section(palette, num, title))

try:
    import cairosvg
    cairosvg.svg2png(url=str(OUT / "social-preview.svg"),
                     write_to=str(OUT / "social-preview.png"),
                     output_width=1280)
except ImportError:
    pass

print(f"wrote README SVGs for {SIZE_TEXT}; C lines {C_LINES:,}; test lines {TEST_LINES:,}")
