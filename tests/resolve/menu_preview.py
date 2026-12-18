"""
RESOLVE - prévia aproximada do resolve.menu (fora do jogo), para conferir
o layout. Fonte e valores são de exemplo: o jogo usa as fontes dele.
Uso: python3 menu_preview.py <resolve.menu> <saida.png>
"""
import re
import sys

import cairo

src = open(sys.argv[1], encoding="ascii").read()
W, H = 1920, 1080
sx, sy = W / 640.0, H / 480.0
surf = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H)
ctx = cairo.Context(surf)
ctx.set_source_rgb(0.05, 0.08, 0.2)
ctx.paint()

SAMPLE = {"m_estilo": "Resolve", "m_bots": "Nivel do /addbot", "b_bloqueio": "MOUSE2", "b_alt": "MOUSE3",
          "b_finta": "1", "b_menu": "F7"}


def color(s):
    return [float(v) for v in s.split()[:4]]


for block in re.findall(r"itemDef\s*\{(.*?)\n\t\t\}", src, re.S):
    def get(k):
        m = re.search(r"^\s*" + k + r"\s+(.*?)\s*(//.*)?$", block, re.M | re.I)
        return m.group(1) if m else None
    name = (get("name") or "").strip('"')
    x, y, w, h = (float(v) for v in get("rect").split())
    if get("style") and get("backcolor"):
        r, g, b, a = color(get("backcolor"))
        ctx.set_source_rgba(r, g, b, a)
        ctx.rectangle(x * sx, y * sy, w * sx, h * sy)
        ctx.fill()
    if get("border") and get("bordercolor"):
        r, g, b, a = color(get("bordercolor"))
        ctx.set_source_rgba(r, g, b, a)
        ctx.set_line_width(2)
        ctx.rectangle(x * sx, y * sy, w * sx, h * sy)
        ctx.stroke()
    text = get("text")
    if not text:
        continue
    text = text.strip('"')
    scale = float(get("textscale") or 1)
    font = int((get("font") or "2").split()[0])
    size = (30 if font == 3 else 26) * scale * sy
    ctx.select_font_face("DejaVu Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if font == 3 else cairo.FONT_WEIGHT_NORMAL)
    ctx.set_font_size(size)
    align = int((get("textalign") or "0").split()[0])
    ax = float((get("textalignx") or "0").split()[0])
    ay = float((get("textaligny") or "0").split()[0])
    tw = ctx.text_extents(text).x_advance
    px = (x + ax) * sx
    if align == 1:
        px -= tw / 2
    elif align == 2:
        px -= tw
    py = (y + ay) * sy + size * 0.85
    r, g, b, a = color(get("forecolor") or "1 1 1 1")
    ctx.set_source_rgba(r, g, b, a)
    ctx.move_to(px, py)
    ctx.show_text(text)
    typ = int((get("type") or "0").split()[0])
    if typ in (12, 13):
        val = SAMPLE.get(name, "Ligado")
        ctx.set_source_rgba(1, 0.69, 0.13, 1)
        ctx.move_to(px + tw + 8 * sx, py)
        ctx.show_text(val)
    if typ == 10:
        bx = px + tw + 8 * sx
        ctx.set_source_rgba(0.6, 0.6, 0.7, 1)
        ctx.rectangle(bx, py - size * 0.45, 96 * sx, 3 * sy)
        ctx.fill()
        ctx.rectangle(bx + 32 * sx, py - size * 0.8, 6 * sx, size * 0.8)
        ctx.fill()

ctx.set_source_rgba(0.95, 0.96, 0.98, 0.8)
ctx.set_font_size(0.55 * 26 * sy)
t = "Segure para erguer a guarda. Soltar no meio da aparada libera o ataque na hora."
ctx.move_to(320 * sx - ctx.text_extents(t).x_advance / 2, 420 * sy + 12)
ctx.show_text(t)
surf.write_to_png(sys.argv[2])
