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


def saber_art():
	"""lâmina e rastro do Resolve (cg_resolve_trail.c): brilho, núcleo, leque e borda.
	Tudo branco; a cor do sabre vai nos vértices, então qualquer RGB serve"""
	import numpy as np
	from PIL import Image
	os.makedirs(OUT, exist_ok=True)

	def halo(d):
		v = 0.78 * np.exp(-6.0 * d * d) + 0.22 * np.exp(-1.8 * d * d)
		return v * np.clip((1.0 - d) / 0.35, 0, 1) ** 1.2

	def ramp(d, edge, soft):
		return np.clip((edge + soft - d) / (2 * soft), 0, 1)

	def put(name, arr):
		Image.fromarray(np.clip(arr * 255 + 0.5, 0, 255).astype(np.uint8)).save(os.path.join(OUT, name + ".png"))

	# brilho: bolinhas somadas ao longo da lâmina (RT_SABER_GLOW, espaçadas em 0,65 raio)
	n = 64
	c = (np.arange(n) + 0.5) / n * 2 - 1
	x, y = np.meshgrid(c, c)
	g = halo(np.hypot(x, y)) * 0.60
	put("saber_glow", np.repeat(g[..., None], 3, axis=2))

	# núcleo: cápsula branca com a ponta arredondada (RT_LINE; vertical = comprimento)
	w, h = 32, 256
	x = np.abs((np.arange(w) + 0.5) / w * 2 - 1)[None, :]
	t = (np.arange(h) + 0.5) / h
	end = np.minimum(t, 1 - t)[:, None]			# distância até a ponta, em fração do comprimento
	body = np.sqrt(np.clip(end / 0.045, 0, 1) * (2 - np.clip(end / 0.045, 0, 1)))
	a = ramp(x, 0.70 * body, 0.22) * np.clip(end / 0.006, 0, 1)
	put("saber_core", np.repeat(a[..., None], 3, axis=2))

	# borda do leque: horizontal = de lado a lado da fita, vertical = comprimento, com as
	# pontas da cápsula no primeiro e no último quarto (1,5 raio cada)
	w, h = 64, 128
	x = np.abs((np.arange(w) + 0.5) / w * 2 - 1)[None, :]
	t = (np.arange(h) + 0.5) / h
	out = np.clip(1.0 - np.minimum(t, 1 - t) / 0.25 * 1.5, 0, 1)[:, None]		# quanto passou da ponta, em raios
	d = np.hypot(x, out)
	put("saber_edge", np.repeat((halo(d) * 0.82)[..., None], 3, axis=2))
	core = ramp(d, 0.17, 0.10)
	put("saber_edgecore", np.dstack([np.ones((h, w))] * 3 + [core]))

	def shader(name, *stages):
		shaders.extend(["gfx/rs/" + name, "{", "\tnopicmip", "\tnoTC", "\tcull\ttwosided"])
		for st in stages:
			shaders.extend(["\t{"] + ["\t\t" + l for l in st] + ["\t}"])
		shaders.extend(["}", ""])

	add = "blendFunc GL_ONE GL_ONE"
	shader("saber_glow", ("clampmap gfx/rs/saber_glow.png", add, "glow", "rgbGen vertex"))
	shader("saber_core", ("clampmap gfx/rs/saber_core.png", add, "rgbGen vertex"))
	shader("saber_fan", ("map $whiteimage", add, "rgbGen vertex"))
	shader("ghost", ("map $whiteimage", "blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA", "rgbGen lightingDiffuse", "alphaGen const 0.28"))	# 1.3.0: duelista visto de fora, translúcido
	shader("rope", ("map $whiteimage", "rgbGen vertex"))	# 1.3.0: corda do gancho
	shader("hook_tip", ("clampmap gfx/rs/saber_glow.png", add, "glow", "rgbGen vertex"))
	shader("saber_edge", ("clampmap gfx/rs/saber_edge.png", add, "glow", "rgbGen vertex"),
		   ("clampmap gfx/rs/saber_edgecore.png", "blendFunc GL_SRC_ALPHA GL_ONE", "rgbGen identityLighting", "alphaGen vertex"))


def kyber_art():
	"""cristal kyber da tela do sabre: corpo facetado em tons de cinza (a cor vem do código),
	luzes brancas por cima e uma versão multicolorida para a cor livre"""
	import colorsys
	N = 128

	def pts(raw, ang=0.20, sc=1.0):
		# desenhado de pé e inclinado um pouco
		ca, sa = math.cos(ang), math.sin(ang)
		return [((x * ca - y * sa) * sc * N + N / 2, (x * sa + y * ca) * sc * N + N / 2) for x, y in raw]

	# contorno e arestas internas, em frações do lado, com a origem no centro
	top, tl, tr_, tm = (0.03, -0.47), (-0.17, -0.27), (0.18, -0.24), (0.045, -0.20)
	bl, br, bm, bot = (-0.20, 0.22), (0.16, 0.26), (0.01, 0.30), (-0.05, 0.47)
	ml, mr = (-0.205, -0.02), (0.205, 0.02)
	facets = [
		([top, tl, tm], 0.80), ([top, tm, tr_], 0.52),
		([tl, ml, bl, bm, tm], 0.62), ([tm, bm, br, mr, tr_], 0.36),
		([bl, bot, bm], 0.44), ([bm, bot, br], 0.24),
	]
	chip = [([(-0.33, 0.10), (-0.25, 0.02), (-0.24, 0.34), (-0.31, 0.38)], 0.50), ([(0.25, 0.14), (0.32, 0.20), (0.28, 0.40), (0.22, 0.36)], 0.34)]

	def path(c, poly):
		p = pts(poly)
		c.move_to(*p[0])
		for q in p[1:]:
			c.line_to(*q)
		c.close_path()

	def body(tone):
		s, c = surface(N, N)
		for poly, lum in chip + facets:
			path(c, poly)
			c.set_source(tone(poly, lum))
			c.fill_preserve()
			c.set_line_width(1.0)	# fecha a emenda entre as facetas
			c.stroke()
		return s

	def gray(poly, lum):
		ys = [p[1] for p in pts(poly)]
		g = cairo.LinearGradient(0, min(ys), 0, max(ys))
		g.add_color_stop_rgb(0, *[min(1, lum * 1.25 + 0.08)] * 3)
		g.add_color_stop_rgb(1, *[lum * 0.82] * 3)
		return g

	def rainbow(poly, lum):
		ys = [p[1] for p in pts(poly)]
		g = cairo.LinearGradient(0, 0.05 * N, N * 0.25, 0.95 * N)
		for i in range(9):
			r, gg, b = colorsys.hsv_to_rgb(i / 8 * 0.86, 0.80, 1.0)
			k = 0.45 + 0.75 * lum
			g.add_color_stop_rgb(i / 8, min(1, r * k + 0.05), min(1, gg * k + 0.05), min(1, b * k + 0.05))
		return g

	save(body(gray), "kyber")
	save(body(rainbow), "kyber_rgb")

	# luzes: arestas claras e um reflexo na faceta da esquerda
	s, c = surface(N, N)
	c.set_line_cap(cairo.LINE_CAP_ROUND)
	c.set_line_join(cairo.LINE_JOIN_ROUND)
	for line, w, a in (([top, tm, bm, bot], 2.2, 0.85), ([tl, tm, tr_], 1.6, 0.55), ([bl, bm, br], 1.5, 0.35),
					   ([top, tl, ml, bl, bot], 1.6, 0.55), ([top, tr_, mr, br, bot], 1.4, 0.28)):
		p = pts(line)
		c.move_to(*p[0])
		for q in p[1:]:
			c.line_to(*q)
		c.set_line_width(w)
		c.set_source_rgba(1, 1, 1, a)
		c.stroke()
	path(c, [(-0.13, -0.20), (-0.07, -0.18), (-0.11, 0.14), (-0.165, 0.12)])
	c.set_source_rgba(1, 1, 1, 0.55)
	c.fill()
	save(s, "kyber_light")


def crosshair_art():
	"""miras do Resolve (1.1.1): branco, para receber cor, com contorno escuro para aparecer em fundo claro"""
	import numpy as np
	from PIL import Image
	N = 128
	C = N / 2

	def draw(name, strokes, w=7.0):
		s, c = surface(N, N)
		c.set_line_cap(cairo.LINE_CAP_BUTT)
		for grow, rgba in ((5.0, (0, 0, 0, 0.75)), (0.0, (1, 1, 1, 1))):
			c.set_source_rgba(*rgba)
			for st in strokes:
				kind = st[0]
				c.new_path()
				if kind == "line":	# x0 y0 x1 y1 em frações a partir do centro
					x0, y0, x1, y1 = [C + v * N for v in st[1:5]]
					d = math.hypot(x1 - x0, y1 - y0)
					ex, ey = (x1 - x0) / d * grow / 2, (y1 - y0) / d * grow / 2
					c.move_to(x0 - ex, y0 - ey)
					c.line_to(x1 + ex, y1 + ey)
					c.set_line_width((st[5] if len(st) > 5 else w) + grow)
					c.stroke()
				elif kind == "dot":
					c.arc(C, C, st[1] * N + grow / 2, 0, 2 * math.pi)
					c.fill()
				elif kind == "arc":
					r, a0, a1 = st[1] * N, math.radians(st[2]), math.radians(st[3])
					e = grow / 2 / r if a1 - a0 < 6.2 else 0
					c.arc(C, C, r, a0 - e, a1 + e)
					c.set_line_width(w + grow)
					c.stroke()
				elif kind == "poly":
					c.set_line_join(cairo.LINE_JOIN_MITER)
					for i, (px, py) in enumerate(st[1]):
						(c.line_to if i else c.move_to)(C + px * N, C + py * N)
					if st[2]:
						c.close_path()
					c.set_line_width(w + grow)
					c.stroke()
		save(s, "crosshair/" + name)

	def cross(a, b, sides="lrud"):
		d = {"l": (-b, 0, -a, 0), "r": (a, 0, b, 0), "u": (0, -b, 0, -a), "d": (0, a, 0, b)}
		return [("line",) + d[k] for k in sides]

	os.makedirs(os.path.join(OUT, "crosshair"), exist_ok=True)
	dot = [("dot", 0.05)]
	draw("01_dot", [("dot", 0.09)])
	draw("02_cross", [("line", -0.30, 0, 0.30, 0), ("line", 0, -0.30, 0, 0.30)])
	draw("03_gap", cross(0.12, 0.38))
	draw("04_gap_dot", cross(0.15, 0.40) + dot)
	draw("05_tee", cross(0.12, 0.38, "lrd"))
	draw("06_tee_dot", cross(0.15, 0.40, "lrd") + dot)
	draw("07_circle", [("arc", 0.34, 0, 360)])
	draw("08_circle_dot", [("arc", 0.34, 0, 360)] + dot)
	draw("09_arcs", [("arc", 0.36, a - 28, a + 28) for a in (0, 90, 180, 270)] + dot)
	draw("10_scope", [("arc", 0.30, 0, 360)] + cross(0.22, 0.44))
	draw("11_x", [("line", s * 0.12, t * 0.12, s * 0.30, t * 0.30) for s in (-1, 1) for t in (-1, 1)])
	draw("12_chevron", [("poly", [(-0.24, 0.24), (0, 0.0), (0.24, 0.24)], False)])
	draw("13_chevron_dot", [("poly", [(-0.28, 0.36), (0, 0.10), (0.28, 0.36)], False)] + dot)
	draw("14_diamond", [("poly", [(0, -0.32), (0.32, 0), (0, 0.32), (-0.32, 0)], True)] + dot)
	draw("15_brackets", [("poly", [(s * 0.20, -0.32), (s * 0.34, -0.32), (s * 0.34, 0.32), (s * 0.20, 0.32)], False) for s in (-1, 1)] + dot)
	draw("16_guard", [("arc", 0.36, 150, 210), ("arc", 0.36, -30, 30)] + dot)

	# "sem mira", para a lista
	s, c = surface(N, N)
	c.set_source_rgba(0.60, 0.68, 0.76, 0.6)
	c.set_line_width(6)
	c.arc(C, C, 0.26 * N, 0, 2 * math.pi)
	c.stroke()
	c.move_to(C - 0.18 * N, C + 0.18 * N)
	c.line_to(C + 0.18 * N, C - 0.18 * N)
	c.stroke()
	save(s, "crosshair_none")

	# anel do bloqueio perfeito na mira
	n = 256
	yy, xx = np.mgrid[0:n, 0:n]
	d = np.hypot(xx - (n - 1) / 2, yy - (n - 1) / 2) / (n / 2)
	a = np.exp(-((d - 0.80) / 0.035) ** 2) + 0.45 * np.exp(-((d - 0.76) / 0.12) ** 2)
	a[d > 0.98] = 0
	im = np.zeros((n, n, 4))
	im[..., :3] = 255
	im[..., 3] = np.clip(a, 0, 1) * 255
	s, _ = surface(n, n)
	save(s, "crosshair_flash")
	Image.fromarray(im.astype(np.uint8), "RGBA").save(os.path.join(OUT, "crosshair_flash.png"))


def reticles(n=256):
	"""miras das armas de fogo (1.2.0): traço branco com contorno escuro, para ler em parede clara e escura.
	A forma vai até 86% da metade da imagem (cg_resolve_hud.c conta com isso)."""
	R = n / 2 * 0.86
	def arc(c, r, mid, half):
		c.new_sub_path()
		c.arc(0, 0, r, math.radians(mid - half), math.radians(mid + half))
	def tick(c, ang, r0, r1):
		a = math.radians(ang)
		c.move_to(math.cos(a) * r0, math.sin(a) * r0)
		c.line_to(math.cos(a) * r1, math.sin(a) * r1)
	def pistol(c):		# quatro arcos curtos nas diagonais
		for a in (45, 135, 225, 315):
			arc(c, R * .92, a, 17)
	def rifle(c):		# traços em cima, embaixo e dos lados, e dois arcos
		for a in (0, 90, 180):
			tick(c, a, R * .62, R * .96)
		for a in (-45, 225):
			arc(c, R * .90, a, 20)
	def precise(c):		# anel fino e quatro traços longos para dentro
		arc(c, R * .94, 0, 180)
		for a in (0, 90, 180, 270):
			tick(c, a, R * .42, R * .94)
	def bow(c):			# duas pontas de flecha deitadas e um traço embaixo
		for s in (-1, 1):
			c.move_to(s * R * .62, -R * .52); c.line_to(s * R * .95, 0); c.line_to(s * R * .62, R * .52)
		tick(c, 90, R * .58, R * .92)
	def auto(c):		# três arcos longos
		for a in (-90, 30, 150):
			arc(c, R * .92, a, 40)
		tick(c, 90, R * .66, R * .92)
	def ion(c):			# hexágono aberto nos lados
		for k in range(6):
			a0, a1 = math.radians(60 * k - 90 + 9), math.radians(60 * k - 90 + 51)
			c.move_to(math.cos(a0) * R * .93, math.sin(a0) * R * .93)
			c.line_to(math.cos(a1) * R * .93, math.sin(a1) * R * .93)
	def wide(c):		# parênteses largos
		arc(c, R * .93, 0, 42)
		arc(c, R * .93, 180, 42)
		for a in (90, 270):
			tick(c, a, R * .78, R * .93)
	def heavy(c):		# cantos de um quadrado
		q, d = R * .74, R * .30
		for sx in (-1, 1):
			for sy in (-1, 1):
				c.move_to(sx * q, sy * (q - d)); c.line_to(sx * q, sy * q); c.line_to(sx * (q - d), sy * q)
	for name, draw in (("pistol", pistol), ("rifle", rifle), ("precise", precise), ("bow", bow), ("auto", auto), ("ion", ion), ("wide", wide), ("heavy", heavy)):
		s, c = surface(n, n)
		c.translate(n / 2, n / 2)
		c.set_line_cap(cairo.LINE_CAP_BUTT)
		c.set_line_join(cairo.LINE_JOIN_MITER)
		thin = 0.62 if name == "precise" else 1.0
		draw(c)
		c.set_source_rgba(0.02, 0.03, 0.05, 0.55)
		c.set_line_width((9.0 * thin + 6.0) * n / 256)
		c.stroke_preserve()
		c.set_source_rgba(1, 1, 1, 1)
		c.set_line_width(9.0 * thin * n / 256)
		c.stroke()
		save(s, "reticle_" + name)


def no_icon(n=128):
	"""silhueta para personagem sem icon_default (lista de personagens, 1.1.1)"""
	s, c = surface(n, n)
	c.set_source_rgba(0.60, 0.68, 0.76, 0.55)
	c.arc(n * 0.5, n * 0.33, n * 0.15, 0, 2 * math.pi)
	c.fill()
	c.move_to(n * 0.20, n * 0.80)
	c.curve_to(n * 0.21, n * 0.58, n * 0.34, n * 0.53, n * 0.5, n * 0.53)
	c.curve_to(n * 0.66, n * 0.53, n * 0.79, n * 0.58, n * 0.80, n * 0.80)
	c.close_path()
	c.fill()
	return s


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
	saber_art()
	kyber_art()
	save(cursor(), "cursor")
	save(no_icon(), "no_icon")
	crosshair_art()
	reticles()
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
