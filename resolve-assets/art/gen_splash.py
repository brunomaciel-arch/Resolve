#!/usr/bin/env python3
"""
RESOLVE — tela de abertura do jogo (menu/splash).

O renderizador do OpenJK desenha a imagem "menu/splash" na tela inteira logo ao iniciar
(R_Splash em rd-vanilla/tr_init.cpp), antes de qualquer módulo do mod rodar. Sem extensão,
o motor tenta .jpg primeiro, e a pasta do mod vem antes do jogo base: um menu/splash.jpg no
zz_resolve.pk3 troca a marca do Jedi Academy pela do Resolve, sem mexer no motor.

A imagem é esticada para a janela inteira: desenhada em 1920x1080 (16:9) e gravada em
2048x1024 (potência de dois), volta à proporção certa numa tela 16:9.

Uso: python3 resolve-assets/art/gen_splash.py   (precisa de art/out/resolve_duel_4k.png,
     gerado por gen_duel_art.py)
Saída: resolve-assets/pk3/menu/splash.jpg
"""
import os
import sys

import cairo
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.join(HERE, "out", "resolve_duel_4k.png")
OUT = os.path.join(HERE, "..", "pk3", "menu", "splash.jpg")

W, H = 1920, 1080
INK = (0.043, 0.059, 0.078)
CYAN = (0.247, 0.878, 1.0)
WHITE = (0.949, 0.965, 0.980)
RED = (1.0, 0.231, 0.306)


def spaced(c, x, y, text, gap):
	for ch in text:
		c.move_to(x, y)
		c.show_text(ch)
		x += c.text_extents(ch).x_advance + gap
	return x


def main():
	# fundo: a arte do duelo, escurecida, puxada para a direita
	art = Image.open(ART).convert("RGB")
	aw, ah = art.size
	scale = H / ah * 1.04
	art = art.resize((int(aw * scale), int(ah * scale)), Image.LANCZOS)
	ox = art.width - W - int(art.width * 0.02)
	oy = (art.height - H) // 2
	bg = np.asarray(art.crop((ox, oy, ox + W, oy + H))).astype(np.float32) / 255.0
	bg *= 0.62

	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
	c = cairo.Context(s)
	# véu: escuro à esquerda (onde vai a marca) e embaixo
	g = cairo.LinearGradient(0, 0, W, 0)
	g.add_color_stop_rgba(0.0, *INK, 0.96)
	g.add_color_stop_rgba(0.38, *INK, 0.82)
	g.add_color_stop_rgba(0.62, *INK, 0.15)
	g.add_color_stop_rgba(1.0, *INK, 0.0)
	c.set_source(g); c.paint()
	g = cairo.LinearGradient(0, H * 0.6, 0, H)
	g.add_color_stop_rgba(0.0, *INK, 0.0)
	g.add_color_stop_rgba(1.0, *INK, 0.9)
	c.set_source(g); c.paint()

	# emblema (o mesmo losango da marca dos menus)
	cx, cy, r = 250, 520, 92
	c.set_line_width(10)
	c.set_source_rgba(*CYAN, 1)
	c.move_to(cx, cy - r + 8); c.line_to(cx + r - 8, cy); c.line_to(cx, cy + r - 8); c.line_to(cx - r + 8, cy); c.close_path()
	c.stroke()
	k = r * 0.6
	c.set_source_rgba(*RED, 1)
	c.move_to(cx, cy - k); c.line_to(cx + k, cy); c.line_to(cx, cy + k); c.line_to(cx - k, cy); c.close_path()
	c.fill()
	c.set_source_rgba(*WHITE, 1)
	sl = 15
	c.move_to(cx - r * 1.15 + sl, cy - 7); c.line_to(cx + r * 1.15, cy - 7); c.line_to(cx + r * 1.15 - sl, cy + 7)
	c.line_to(cx - r * 1.15, cy + 7); c.close_path()
	c.fill()

	tx = 390
	c.select_font_face("Rajdhani SemiBold")
	c.set_font_size(30)
	c.set_source_rgba(*WHITE, 0.62)
	spaced(c, tx + 4, 438, "STAR WARS \u00b7 JEDI ACADEMY", 10)
	c.select_font_face("Rajdhani", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
	c.set_font_size(176)
	c.set_source_rgba(*WHITE, 1)
	end = spaced(c, tx, 580, "RESOLVE", 12)
	c.select_font_face("Rajdhani SemiBold")
	c.set_font_size(34)
	c.set_source_rgba(*CYAN, 0.95)
	spaced(c, tx + 6, 640, "TIMED SABER COMBAT", 8)
	# linha fina sob a marca
	c.set_source_rgba(*WHITE, 0.18)
	c.rectangle(tx + 6, 676, end - tx - 6, 2)
	c.fill()
	c.select_font_face("JetBrains Mono")
	c.set_font_size(22)
	c.set_source_rgba(*WHITE, 0.5)
	c.move_to(tx + 6, 716)
	c.show_text("OpenJK")

	s.flush()
	ov = np.ndarray((H, W, 4), np.uint8, s.get_data()).astype(np.float32) / 255.0
	a = ov[..., 3:4]
	rgb = ov[..., [2, 1, 0]]	# cairo: BGRA pré-multiplicado
	img = bg * (1 - a) + rgb
	img = Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8), "RGB")
	os.makedirs(os.path.dirname(OUT), exist_ok=True)
	img.save(os.path.join(HERE, "out", "splash_1080.png"))
	# desde a 1.0 a abertura é a só com a marca (gen_splash_logo.py); esta só vai ao pk3 com --pk3
	if "--pk3" in sys.argv:
		img.resize((2048, 1024), Image.LANCZOS).save(OUT, quality=92, subsampling=0)
		print("ok:", os.path.normpath(OUT))


if __name__ == "__main__":
	main()
