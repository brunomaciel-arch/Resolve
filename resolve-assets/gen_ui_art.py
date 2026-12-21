#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: texturas da interface nova (formas, sombras, cursor, marca) e o shader delas.

Formas brancas com bordas suavizadas (cairo); a cor vem do código na hora de desenhar.
Com mipmaps para ficarem limpas quando aparecem pequenas. PNG RGBA (o leitor do jogo
só aceita RGB e RGBA).

Uso: python3 resolve-assets/gen_ui_art.py
Saída: resolve-assets/pk3/gfx/rs/*.png e resolve-assets/pk3/shaders/rs_ui.shader
"""
import math
import os

import cairo

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "pk3", "gfx", "rs")
SHADER = os.path.join(HERE, "pk3", "shaders", "rs_ui.shader")

INK = (0.043, 0.059, 0.078)
DEEP = (0.024, 0.039, 0.078)
CYAN = (0.247, 0.878, 1.0)
WHITE = (0.949, 0.965, 0.980)
RED = (1.0, 0.231, 0.306)

shaders = []


def surface(w, h):
	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
	c = cairo.Context(s)
	c.set_antialias(cairo.ANTIALIAS_BEST)
	return s, c


def bleed(path):
	"""pinta os pixels transparentes com a cor do vizinho mais próximo: sem franja escura
	quando a placa de vídeo filtra a borda (a imagem não é pré-multiplicada)"""
	import numpy as np
	from PIL import Image
	im = np.array(Image.open(path).convert("RGBA")).astype(np.float32)
	rgb, a = im[..., :3], im[..., 3]
	known = a > 0
	if known.all() or not known.any():
		return
	for _ in range(16):
		if known.all():
			break
		acc = np.zeros_like(rgb)
		cnt = np.zeros(a.shape, np.float32)
		for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, 1), (-1, 1), (1, -1)):
			sh = np.roll(np.roll(known, dy, 0), dx, 1)
			acc += np.roll(np.roll(rgb, dy, 0), dx, 1) * sh[..., None]
			cnt += sh
		grow = (~known) & (cnt > 0)
		rgb[grow] = acc[grow] / cnt[grow][:, None]
		known = known | grow
	rgb[~known] = rgb[known].mean(axis=0)
	im[..., :3] = rgb
	Image.fromarray(im.round().astype(np.uint8), "RGBA").save(path)


def pot(path):
	from PIL import Image
	"""o leitor de PNG do motor recusa lados que não são potência de dois ("could not find"):
	estica para a potência de dois mais próxima; o retângulo onde a imagem é desenhada não muda"""
	im = Image.open(path)
	w, h = im.size
	nw, nh = (1 << max(0, round(math.log2(v))) for v in (w, h))
	if (nw, nh) != (w, h):
		im.resize((nw, nh), Image.LANCZOS).save(path)


def save(s, name, mip=True, clamp=True):
	os.makedirs(OUT, exist_ok=True)
	s.write_to_png(os.path.join(OUT, name + ".png"))  # cairo grava RGBA de 8 bits
	pot(os.path.join(OUT, name + ".png"))
	bleed(os.path.join(OUT, name + ".png"))
	lines = ["gfx/rs/" + name, "{", "\tnopicmip", "\tnoTC"]
	if not mip:
		lines.append("\tnomipmaps")
	lines += ["\t{", ("\t\tclampmap" if clamp else "\t\tmap") + " gfx/rs/%s.png" % name,
			  "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA", "\t\trgbGen vertex", "\t\talphaGen vertex",
			  "\t}", "}", ""]
	shaders.extend(lines)


def diamond(n=128, line=0):
	s, c = surface(n, n)
	pad = 2
	r = n / 2 - pad
	c.move_to(n / 2, pad)
	c.line_to(n - pad, n / 2)
	c.line_to(n / 2, n - pad)
	c.line_to(pad, n / 2)
	c.close_path()
	c.set_source_rgba(1, 1, 1, 1)
	if line:
		c.set_line_width(line)
		c.set_line_join(cairo.LINE_JOIN_MITER)
		# contorno por dentro para não cortar nas pontas
		k = (r - line * 0.75) / r
		c.new_path()
		c.move_to(n / 2, n / 2 - r * k)
		c.line_to(n / 2 + r * k, n / 2)
		c.line_to(n / 2, n / 2 + r * k)
		c.line_to(n / 2 - r * k, n / 2)
		c.close_path()
		c.stroke()
	else:
		c.fill()
	return s


def triangle(pts, n=64):
	s, c = surface(n, n)
	c.move_to(*[v * n for v in pts[0]])
	for p in pts[1:]:
		c.line_to(*[v * n for v in p])
	c.close_path()
	c.set_source_rgba(1, 1, 1, 1)
	c.fill()
	return s


def gradient(w, h, horizontal):
	s, c = surface(w, h)
	g = cairo.LinearGradient(0, 0, w if horizontal else 0, 0 if horizontal else h)
	# curva suave (ease) em vez de linear, sem faixa marcada
	for i in range(17):
		t = i / 16
		a = (1 - t) ** 1.6 if horizontal else t ** 1.6
		g.add_color_stop_rgba(t, 1, 1, 1, a)
	c.set_source(g)
	c.paint()
	return s


def vignette(n=512):
	s, c = surface(n, n)
	g = cairo.RadialGradient(n / 2, n / 2, n * 0.25, n / 2, n / 2, n * 0.75)
	g.add_color_stop_rgba(0, 0, 0, 0, 0)
	g.add_color_stop_rgba(0.6, 0, 0, 0, 0.18)
	g.add_color_stop_rgba(1, 0, 0, 0, 0.62)
	c.set_source(g)
	c.paint()
	return s


def cursor(n=64):
	"""seta fina: ponta em (2,2), corpo branco, borda escura, fio ciano"""
	s, c = surface(n, n)
	pts = [(3, 3), (3, 46), (15, 35), (23, 55), (31, 51), (23, 32), (40, 32)]
	c.move_to(*pts[0])
	for p in pts[1:]:
		c.line_to(*p)
	c.close_path()
	c.set_line_join(cairo.LINE_JOIN_MITER)
	c.set_source_rgba(*INK, 0.95)
	c.set_line_width(5)
	c.stroke_preserve()
	c.set_source_rgba(*WHITE, 1)
	c.fill()
	c.move_to(5.5, 8)
	c.line_to(5.5, 40)
	c.set_source_rgba(*CYAN, 1)
	c.set_line_width(2.2)
	c.stroke()
	return s


def solid(rgb, a=1.0, n=8):
	s, c = surface(n, n)
	c.set_source_rgba(*rgb, a)
	c.paint()
	return s


def hl_row(rgb):
	"""realce de linha para os menus originais com o tema: faixa clara e fio de cor à esquerda"""
	s, c = surface(256, 32)
	g = cairo.LinearGradient(0, 0, 256, 0)
	g.add_color_stop_rgba(0, 1, 1, 1, 0.10)
	g.add_color_stop_rgba(1, 1, 1, 1, 0.02)
	c.set_source(g)
	c.paint()
	c.set_source_rgba(*rgb, 1)
	c.rectangle(0, 0, 3, 32)
	c.fill()
	return s


def panel():
	s, c = surface(256, 256)
	c.set_source_rgba(*INK, 0.86)
	c.paint()
	c.set_source_rgba(*CYAN, 0.9)
	c.rectangle(0, 0, 256, 2)
	c.fill()
	return s


def bg_classic(n=512):
	s, c = surface(n, n)
	g = cairo.LinearGradient(0, 0, n, n)
	g.add_color_stop_rgb(0, 0.07, 0.09, 0.13)
	g.add_color_stop_rgb(1, *DEEP)
	c.set_source(g)
	c.paint()
	rg = cairo.RadialGradient(n * 0.7, n * 0.3, 10, n * 0.7, n * 0.3, n * 0.8)
	rg.add_color_stop_rgba(0, 0.25, 0.35, 0.45, 0.25)
	rg.add_color_stop_rgba(1, 0, 0, 0, 0)
	c.set_source(rg)
	c.paint()
	# linhas finas em diagonal, bem apagadas (eco das lâminas da HUD)
	c.set_source_rgba(1, 1, 1, 0.025)
	c.set_line_width(1)
	for i in range(-n, n, 24):
		c.move_to(i, n)
		c.line_to(i + n * 0.6, 0)
	c.stroke()
	return s


def wordmark(w=1024, h=268):
	"""marca para o lugar do logotipo nos menus originais (proporção 428x112)"""
	s, c = surface(w, h)
	cx, cy, r = 120, h / 2, 74
	c.set_line_width(8)
	c.set_source_rgba(*CYAN, 1)
	c.move_to(cx, cy - r + 6); c.line_to(cx + r - 6, cy); c.line_to(cx, cy + r - 6); c.line_to(cx - r + 6, cy); c.close_path()
	c.stroke()
	k = r * 0.6
	c.set_source_rgba(*RED, 1)
	c.move_to(cx, cy - k); c.line_to(cx + k, cy); c.line_to(cx, cy + k); c.line_to(cx - k, cy); c.close_path()
	c.fill()
	c.set_source_rgba(*WHITE, 1)
	sl = 12
	c.move_to(cx - r * 1.15 + sl, cy - 6); c.line_to(cx + r * 1.15, cy - 6); c.line_to(cx + r * 1.15 - sl, cy + 6); c.line_to(cx - r * 1.15, cy + 6); c.close_path()
	c.fill()
	c.select_font_face("Rajdhani SemiBold")
	c.set_font_size(30)
	c.set_source_rgba(*WHITE, 0.6)
	x = 240
	for ch in "STAR WARS \u00b7 JEDI ACADEMY":	# o jogo base pequeno em cima, RESOLVE em destaque
		c.move_to(x, 92); c.show_text(ch); x += c.text_extents(ch).x_advance + 10
	c.select_font_face("Rajdhani", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
	c.set_font_size(108)
	c.set_source_rgba(*WHITE, 1)
	x = 236
	for ch in "RESOLVE":
		c.move_to(x, 176); c.show_text(ch); x += c.text_extents(ch).x_advance + 8
	c.select_font_face("Rajdhani SemiBold")
	c.set_font_size(28)
	c.set_source_rgba(*CYAN, 0.95)
	x = 240
	for ch in "TIMED SABER COMBAT":
		c.move_to(x, 214); c.show_text(ch); x += c.text_extents(ch).x_advance + 6
	return s


def console_bg(w=512, h=512):
	"""fundo do console (~): tinta escura, um degradê leve e uma trama fina"""
	s, c = surface(w, h)
	g = cairo.LinearGradient(0, 0, 0, h)
	g.add_color_stop_rgba(0, 0.035, 0.050, 0.068, 0.97)
	g.add_color_stop_rgba(1, 0.050, 0.075, 0.100, 0.97)
	c.set_source(g)
	c.paint()
	c.set_line_width(1)
	for k in range(-h, w, 16):
		c.move_to(k, h)
		c.line_to(k + h, 0)
	c.set_source_rgba(*CYAN, 0.025)
	c.stroke()
	return s


def write_tga_rle(path, rgb):
	"""TGA tipo 10 (RLE), 24 bits (RGB) ou 32 bits (RGBA), de baixo para cima: o único RLE que o leitor do jogo aceita"""
	import struct
	h, w, ch = rgb.shape
	bits, desc = (32, 8) if ch == 4 else (24, 0)
	out = bytearray(struct.pack("<BBBHHBHHHHBB", 0, 0, 10, 0, 0, 0, 0, 0, w, h, bits, desc))
	for y in range(h - 1, -1, -1):
		if ch == 4:
			row = [bytes((int(p[2]), int(p[1]), int(p[0]), int(p[3]))) for p in rgb[y]]
		else:
			row = [bytes((int(p[2]), int(p[1]), int(p[0]))) for p in rgb[y]]
		i = 0
		while i < w:
			j = i + 1
			while j < w and j - i < 128 and row[j] == row[i]:
				j += 1
			if j - i > 1:
				out.append(0x80 | (j - i - 1))
				out += row[i]
				i = j
				continue
			j = i + 1
			while j < w and j - i < 128 and (j + 1 >= w or row[j] != row[j + 1]):
				j += 1
			out.append(j - i - 1)
			for k in range(i, j):
				out += row[k]
			i = j
	with open(path, "wb") as f:
		f.write(out)


def charset():
	"""grade de letras gfx/2d/charsgrid_med (console do motor, FPS, chat e textos de caracteres fixos do cgame)
	no lugar da do jogo. Mesma disposição da original: 16 x 16 células, o caractere N na linha N/16 e
	coluna N%16, e a letra só na metade esquerda da célula (o motor lê 1/32 de largura por 1/16 de
	altura: proporção 1:2, a do console de 8 x 16). JetBrains Mono, branca; a cor vem de quem desenha."""
	import numpy as np
	from PIL import Image
	size, cell = 1024, 64
	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, size, size)
	c = cairo.Context(s)
	c.select_font_face("JetBrains Mono")
	adv = c.text_extents("M").x_advance or 1.0
	em = 32.0 / adv * c.get_font_matrix().xx	# avanço de uma letra = meia célula (32 px)
	c.set_font_size(em)
	fo = cairo.FontOptions()
	fo.set_antialias(cairo.ANTIALIAS_GRAY)
	fo.set_hint_style(cairo.HINT_STYLE_NONE)
	c.set_font_options(fo)
	c.set_source_rgba(1, 1, 1, 1)
	for code in list(range(33, 127)) + list(range(160, 256)):
		ch = bytes([code]).decode("latin-1")
		row, col = code >> 4, code & 15
		x = col * cell + (32 - c.text_extents(ch).x_advance) / 2
		c.move_to(x, row * cell + 50)
		c.show_text(ch)
	s.flush()
	a = np.ndarray((size, size, 4), np.uint8, s.get_data())
	img = np.zeros((size, size, 4), np.uint8)
	img[..., :3] = 255
	img[..., 3] = a[..., 3]
	d = os.path.join(HERE, "pk3", "gfx", "2d")
	os.makedirs(d, exist_ok=True)
	Image.fromarray(img, "RGBA").save(os.path.join(d, "charsgrid_med.png"))
	write_tga_rle(os.path.join(d, "charsgrid_med.tga"), img)


def console_logo(path, w=1024, h=512):
	"""troca a marca do console de abertura (camada somada sobre as estrelas, antes da interface carregar)"""
	s, c = surface(w, h)
	c.set_source_rgb(0, 0, 0)
	c.paint()
	cx, cy, r = w / 2, h * 0.40, 62
	c.set_line_width(7)
	c.set_source_rgba(*CYAN, 1)
	c.move_to(cx, cy - r); c.line_to(cx + r, cy); c.line_to(cx, cy + r); c.line_to(cx - r, cy); c.close_path()
	c.stroke()
	k = r * 0.58
	c.set_source_rgba(*RED, 1)
	c.move_to(cx, cy - k); c.line_to(cx + k, cy); c.line_to(cx, cy + k); c.line_to(cx - k, cy); c.close_path()
	c.fill()
	c.set_source_rgba(*WHITE, 1)
	L, sl = r * 1.3, 10
	c.move_to(cx - L + sl, cy - 5); c.line_to(cx + L, cy - 5); c.line_to(cx + L - sl, cy + 5); c.line_to(cx - L, cy + 5); c.close_path()
	c.fill()
	c.select_font_face("Rajdhani", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
	c.set_font_size(78)
	text = "RESOLVE"
	sp = 18
	tw = sum(c.text_extents(ch).x_advance for ch in text) + sp * (len(text) - 1)
	x = cx - tw / 2
	c.set_source_rgba(*WHITE, 1)
	for ch in text:
		c.move_to(x, h * 0.74); c.show_text(ch); x += c.text_extents(ch).x_advance + sp
	c.select_font_face("Rajdhani SemiBold")
	c.set_font_size(24)
	sub = "STAR WARS  \u00b7  JEDI ACADEMY"
	tw = c.text_extents(sub).x_advance
	c.set_source_rgba(*CYAN, 0.9)
	c.move_to(cx - tw / 2, h * 0.84); c.show_text(sub)
	from PIL import Image
	import numpy as np
	a = np.ndarray((h, w, 4), np.uint8, s.get_data())
	im = Image.fromarray(a[..., [2, 1, 0]].copy())
	base = os.path.splitext(path)[0]
	im.save(base + ".jpg", quality=92)
	write_tga_rle(base + ".tga", np.array(im))
	im.save(base + ".png")


# RESOLVE 1.0.4: Photo mode
def photo_vignette(n=512):
	"""vinheta do Photo mode: transparente no meio, preta na borda; a força vem da cor (alfa)"""
	s, c = surface(n, n)
	g = cairo.RadialGradient(n / 2, n / 2, n * 0.18, n / 2, n / 2, n * 0.72)
	for i in range(13):
		t = i / 12
		g.add_color_stop_rgba(t, 0, 0, 0, 0.92 * t ** 1.8)
	c.set_source(g)
	c.paint()
	return s


def photo_grain(n=256, seed=7):
	"""ruído de filme que se repete sem emenda: cinza com alfa variando, preto e branco misturados"""
	import numpy as np
	from PIL import Image
	rng = np.random.default_rng(seed)
	v = rng.normal(0.0, 1.0, (n, n))
	# grão um pouco mais grosso que um pixel: média com os vizinhos (com volta nas bordas)
	v = (v + np.roll(v, 1, 0) * 0.5 + np.roll(v, 1, 1) * 0.5) / 2.0
	v = np.clip(v / 2.2, -1.0, 1.0)
	rgb = np.where(v[..., None] > 0, 255, 0).astype(np.uint8).repeat(3, axis=2)
	a = (np.abs(v) * 150).astype(np.uint8)
	im = np.dstack([rgb, a])
	os.makedirs(OUT, exist_ok=True)
	Image.fromarray(im, "RGBA").save(os.path.join(OUT, "photo_grain.png"))


def photo_shaders():
	"""filtros de cor do Photo mode: misturas sobre a tela inteira, a cor vem do R_SetColor"""
	blends = (("photo_mul", "GL_DST_COLOR GL_ZERO"), ("photo_add", "GL_ONE GL_ONE"), ("photo_dbl", "GL_DST_COLOR GL_SRC_COLOR"))
	for name, bf in blends:
		shaders.extend(["gfx/rs/" + name, "{", "\tnopicmip", "\tnomipmaps", "\t{", "\t\tmap $whiteimage",
						"\t\tblendFunc " + bf, "\t\trgbGen vertex", "\t}", "}", ""])
	# grão: textura repetida (map, não clampmap), sem mipmap para não virar cinza
	shaders.extend(["gfx/rs/photo_grain", "{", "\tnopicmip", "\tnomipmaps", "\tnoTC", "\t{", "\t\tmap gfx/rs/photo_grain.png",
					"\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA", "\t\trgbGen vertex", "\t\talphaGen vertex", "\t}", "}", ""])


def main():
	shaders.extend(["// RESOLVE: gerado por resolve-assets/gen_ui_art.py", ""])
	save(diamond(), "diamond")
	save(diamond(line=7), "diamond_line")
	save(triangle([(0, 1), (1, 0), (1, 1)]), "tri_br")
	save(triangle([(0, 0), (1, 0), (0, 1)]), "tri_tl")
	save(triangle([(0.18, 0.1), (0.86, 0.5), (0.18, 0.9)]), "arrow_r")
	save(triangle([(0.1, 0.18), (0.9, 0.18), (0.5, 0.86)]), "arrow_d")
	save(gradient(256, 8, True), "grad_h", mip=False)
	save(gradient(8, 256, False), "grad_v", mip=False)
	save(vignette(), "vignette", mip=False)
	save(photo_vignette(), "photo_vignette", mip=False)
	photo_grain()
	photo_shaders()
	save(cursor(), "cursor")
	save(solid(INK), "ink", mip=False)
	save(solid((0, 0, 0), 0.0), "empty", mip=False)
	save(hl_row(CYAN), "hl_row", mip=False)
	save(hl_row(RED), "hl_red", mip=False)
	save(panel(), "panel", mip=False)
	save(bg_classic(), "bg_classic")
	save(wordmark(), "wordmark")
	save(console_bg(), "console", mip=False, clamp=False)
	# a marca do console de abertura do jogo (gfx/interface/console_jediacademy): o .jpg é o primeiro
	# formato que o motor procura, então este vence o do jogo base
	logo = os.path.join(HERE, "pk3", "gfx", "interface")
	os.makedirs(logo, exist_ok=True)
	console_logo(os.path.join(logo, "console_jediacademy.jpg"))
	# grade de letras do console e dos textos de caracteres fixos (gfx/2d/charsgrid_med)
	charset()
	os.makedirs(os.path.dirname(SHADER), exist_ok=True)
	with open(SHADER, "w", newline="\r\n") as f:
		f.write("\n".join(shaders))
	print("ok:", len([x for x in os.listdir(OUT)]), "texturas")


if __name__ == "__main__":
	main()
