"""
RESOLVE — monta imagens de prévia da HUD a partir do que o teste da HUD
"desenhou" (RS_HUD_DUMP). Não é o jogo: o fundo é uma cena falsa e a
fonte é uma monoespaçada parecida com a ocr_a do JKA.

Uso: python3 hud_preview.py <dump> <pasta de saída>
"""
import math
import os
import sys

import cairo

SCREENS = [(1920, 1080), (1920, 1080), (1920, 1080), (2560, 1080), (1920, 1080)]


def background(ctx, w, h):
    g = cairo.LinearGradient(0, 0, 0, h)
    g.add_color_stop_rgb(0, 0.10, 0.12, 0.16)
    g.add_color_stop_rgb(0.55, 0.16, 0.17, 0.20)
    g.add_color_stop_rgb(1, 0.07, 0.07, 0.08)
    ctx.set_source(g)
    ctx.rectangle(0, 0, w, h)
    ctx.fill()
    # chão em perspectiva
    ctx.set_source_rgba(1, 1, 1, 0.04)
    ctx.set_line_width(1)
    for i in range(-12, 13):
        ctx.move_to(w / 2 + i * 40, h * 0.55)
        ctx.line_to(w / 2 + i * 260, h)
        ctx.stroke()
    # adversário (silhueta) com o sabre
    cx, cy = w * 0.6, h * 0.5
    ctx.set_source_rgba(0.03, 0.03, 0.04, 0.9)
    ctx.arc(cx, cy - 120, 26, 0, 2 * math.pi)
    ctx.fill()
    ctx.rectangle(cx - 40, cy - 92, 80, 170)
    ctx.fill()
    ctx.set_source_rgba(1, 0.25, 0.25, 0.9)
    ctx.set_line_width(7)
    ctx.move_to(cx - 30, cy - 40)
    ctx.line_to(cx - 190, cy - 160)
    ctx.stroke()


def render(items, title, w, h, out):
    surf = cairo.ImageSurface(cairo.FORMAT_RGB24, w, h)
    ctx = cairo.Context(surf)
    background(ctx, w, h)
    sx, sy = w / 640.0, h / 480.0
    # mira
    ctx.set_source_rgba(1, 1, 1, 0.8)
    ctx.rectangle(w / 2 - 2, h / 2 - 2, 4, 4)
    ctx.fill()
    for it in items:
        if it[0] == "R":
            x, y, ww, hh, r, g, b, a = it[1]
            ctx.set_source_rgba(r, g, b, a)
            ctx.set_antialias(cairo.ANTIALIAS_NONE)  # como o OpenGL do jogo: sem costuras entre faixas
            ctx.rectangle(x * sx, y * sy, ww * sx, hh * sy)
            ctx.fill()
            ctx.set_antialias(cairo.ANTIALIAS_DEFAULT)
        else:
            x, y, s, r, g, b, a, style, text = it[1]
            size = 16 * s * sy
            ctx.select_font_face("DejaVu Sans Mono", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
            ctx.set_font_size(size)
            # r_aspectCorrectFonts 1: letras sem esticar
            ctx.save()
            ctx.translate(x * sx, y * sy + size * 0.85)
            ctx.scale((9 * s * (640 / 480) / (w / h) * sx) / (0.6 * size) if size > 0 else 1, 1)
            if style == 3:  # sombra
                ctx.set_source_rgba(0, 0, 0, a * 0.8)
                ctx.move_to(2, 2)
                ctx.show_text(text)
            ctx.set_source_rgba(r, g, b, a)
            ctx.move_to(0, 0)
            ctx.show_text(text)
            ctx.restore()
    # legenda
    ctx.set_source_rgba(1, 1, 1, 0.55)
    ctx.select_font_face("DejaVu Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
    ctx.set_font_size(22)
    ctx.move_to(24, 40)
    ctx.show_text("Prévia (fora do jogo): " + title + f"  —  {w}x{h}")
    surf.write_to_png(out)


def main():
    dump, outdir = sys.argv[1], sys.argv[2]
    os.makedirs(outdir, exist_ok=True)
    scenes = []
    cur = None
    for line in open(dump, encoding="utf-8"):
        line = line.rstrip("\n")
        if line.startswith("SCENE "):
            cur = {"title": line[6:], "items": [], "rec": False}
            scenes.append(cur)
        elif line == "FRAME":
            cur["rec"] = True
            cur["items"] = []
        elif cur and cur["rec"]:
            p = line.split(" ")
            if p[0] == "R":
                cur["items"].append(("R", [float(v) for v in p[1:9]]))
            elif p[0] == "T":
                vals = [float(v) for v in p[1:8]] + [int(p[8]), " ".join(p[9:])]
                cur["items"].append(("T", vals))
    outs = []
    for i, sc in enumerate(scenes):
        w, h = SCREENS[i] if i < len(SCREENS) else (1920, 1080)
        out = os.path.join(outdir, f"hud_{i + 1}.png")
        render(sc["items"], sc["title"], w, h, out)
        outs.append(out)
    print("\n".join(outs))


if __name__ == "__main__":
    main()
