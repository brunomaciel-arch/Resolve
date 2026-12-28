#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: gera as fontes da interface nova no formato do jogo (.fontdat + imagem).

Por que assim (sem mexer no motor):
  - O OpenJK procura, para cada fonte, as variantes "<nome>_sharp1".."_sharp8" e usa
    a menor que tenha o tamanho que a tela pede (RE_Font_GetVariant). Geramos a base e
    4 variantes maiores (2x, 3x, 4x, 6x), então o texto sai nítido em 1080p e 4K.
  - O 2D do jogo é uma tela virtual de 640x480 esticada; o motor estica cada letra na
    horizontal em telas largas. Geramos um jogo de .fontdat por proporção de tela
    (100 = 4:3, 83 = 16:10, 75 = 16:9, 56 = 21:9, 42 = 32:9) com larguras e avanços já
    comprimidos; o módulo ui escolhe o mais próximo. As imagens são as mesmas para todas
    as proporções (o shader de cada nome aponta para a mesma imagem).
  - Conjunto Latin-1 (acentos do português).

Saída em resolve-assets/pk3: fonts/*.fontdat, fonts/rs/*.png, shaders/rs_fonts.shader
e codemp/ui/rs_fonts.h (medidas para o código centralizar o texto).

Uso: python3 resolve-assets/gen_fonts.py
"""
import os
import struct

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "fonts", "src")
PK3 = os.path.join(HERE, "pk3")
ROOT = os.path.dirname(HERE)

# nome no jogo, arquivo, tamanho do em na base (pixels da tela virtual 640x480), variantes,
# espaçamento extra entre letras (fração do em; o motor não tem, então vai no avanço)
# As variantes são tamanhos absolutos do em, em pixels da tela. O motor usa a menor que
# seja do tamanho pedido ou maior; com variantes próximas (passos de ~20%) o texto fica
# sempre um pouco reduzido, nunca ampliado: nítido de 1080p a 4K. A base (pequena) só
# aparece em telas de 480 linhas.
TEXT_SIZES = (12, 14, 16, 18, 21, 25, 30, 36)
DISP_SIZES = (16, 19, 23, 28, 34, 42, 56, 84)
FONTS = [
	("rs_disp", "rajdhani-latin-600-normal.ttf", 10, DISP_SIZES, 0.0),
	("rs_dispb", "rajdhani-latin-700-normal.ttf", 10, DISP_SIZES, 0.0),
	("rs_text", "inter-latin-400-normal.ttf", 7, TEXT_SIZES, 0.0),
	("rs_textb", "inter-latin-600-normal.ttf", 7, TEXT_SIZES, 0.0),
	("rs_mono", "jetbrains-mono-latin-400-normal.ttf", 7, (12, 14, 16, 19, 23, 28, 34), 0.0),
	("rs_caps", "rajdhani-latin-600-normal.ttf", 10, DISP_SIZES, 0.14),
]
BUCKETS = (100, 83, 75, 56, 42)
# 1.3.3: tamanho extra, só para o desenho próprio (codemp/ui/rs_draw.c): títulos e textos em 4K
BIG = {"rs_disp": 112, "rs_dispb": 112, "rs_text": 50, "rs_textb": 50, "rs_mono": 50}
CHARS = [c for c in range(32, 127)] + [c for c in range(160, 256)]
PAD = 3


def pow2(n):
	p = 1
	while p < n:
		p <<= 1
	return p


_hmtx = {}


def advance(path, c, size):
	"""avanço exato da letra (das medidas da fonte, sem o arredondamento do hinting)"""
	if path not in _hmtx:
		from fontTools.ttLib import TTFont
		tt = TTFont(path)
		_hmtx[path] = (tt.getBestCmap(), tt["hmtx"], tt["head"].unitsPerEm)
	cmap, hmtx, upem = _hmtx[path]
	g = cmap.get(c) or cmap.get(0x2E)
	return hmtx[g][0] * size / upem


def raster(path, size, track=0.0):
	"""desenha os glifos num atlas; devolve (imagem, {código: métricas}, asc, desc, cap)"""
	font = ImageFont.truetype(path, size)
	asc, desc = font.getmetrics()
	cap = -font.getbbox("H", anchor="ls")[1]
	glyphs = {}
	for c in CHARS:
		ch = bytes([c]).decode("latin-1")
		adv = advance(path, c, size) + track * size
		if c in (32, 160):
			glyphs[c] = dict(img=None, w=1, h=1, off=0, base=0, adv=adv)
			continue
		x0, y0, x1, y1 = font.getbbox(ch, anchor="ls")
		w, h = max(1, x1 - x0), max(1, y1 - y0)
		im = Image.new("L", (w + 2 * PAD, h + 2 * PAD), 0)
		ImageDraw.Draw(im).text((PAD - x0, PAD - y0), ch, font=font, fill=255, anchor="ls")
		glyphs[c] = dict(img=im, w=w + 2 * PAD, h=h + 2 * PAD, off=x0 - PAD, base=-y0 + PAD, adv=adv)
	# empacota em prateleiras, largura fixa
	total = sum((g["w"] + 1) * (g["h"] + 1) for g in glyphs.values())
	width = 256
	while width * width < total * 1.15:
		width *= 2
	order = sorted(glyphs, key=lambda c: -glyphs[c]["h"])
	x = y = shelf = 0
	for c in order:
		g = glyphs[c]
		if x + g["w"] > width:
			x, y, shelf = 0, y + shelf + 1, 0
		g["x"], g["y"] = x, y
		x += g["w"] + 1
		shelf = max(shelf, g["h"])
	height = pow2(y + shelf + 1)
	atlas = Image.new("LA", (width, height), (255, 0))
	for c, g in glyphs.items():
		if g["img"] is not None:
			alpha = g["img"]
			white = Image.new("L", alpha.size, 255)
			atlas.paste(Image.merge("LA", (white, alpha)), (g["x"], g["y"]))
	for g in glyphs.values():
		g["s"], g["t"] = g["x"] / width, g["y"] / height
		g["s2"], g["t2"] = (g["x"] + g["w"]) / width, (g["y"] + g["h"]) / height
	return atlas, glyphs, asc, desc, cap


def fontdat(glyphs, asc, desc, squeeze):
	out = bytearray()
	for c in range(256):
		g = glyphs.get(c)
		if g is None:
			out += struct.pack("<hhhhiffff", 0, 0, 0, 0, 0, 0, 0, 0, 0)
			continue
		out += struct.pack("<hhhhiffff",
						   max(1, round(g["w"] * squeeze)), g["h"],
						   max(1, round(g["adv"] * squeeze)), round(g["off"] * squeeze),
						   g["base"], g["s"], g["t"], g["s2"], g["t2"])
	point = asc + desc
	height = round(asc + desc / 2)
	out += struct.pack("<hhhhh", point, height, asc, desc, 0)
	out += b"\0\0"  # sizeof(dfontdat_t) é 7180 (alinhamento de 4)
	assert len(out) == 7180
	return bytes(out)


def main():
	os.makedirs(os.path.join(PK3, "fonts", "rs"), exist_ok=True)
	os.makedirs(os.path.join(PK3, "shaders"), exist_ok=True)
	shader = ["// RESOLVE: gerado por resolve-assets/gen_fonts.py. Uma imagem por tamanho,",
			  "// compartilhada pelas versoes de cada proporcao de tela (so ASCII: o leitor de shaders do jogo).", ""]
	header = ["// RESOLVE: gerado por resolve-assets/gen_fonts.py — não editar à mão.",
			  "#pragma once", "",
			  "// proporções de tela com fontes próprias (100 = 4:3 ... 42 = 32:9)",
			  "static const int rsFontBuckets[] = { %s };" % ", ".join(str(b) for b in BUCKETS),
			  "#define RS_FONT_BUCKETS %d" % len(BUCKETS), "",
			  "// por fonte, na base: altura nominal (pointSize), ascendente, descendente, altura da maiúscula",
			  "// ascr: distância do topo do texto até a linha de base, em frações do em (como o motor calcula)",
			  "// vpoint/voff: por tamanho (base e variantes _sharpN), altura nominal e topo-até-base em pixels",
			  "typedef struct { const char *name; int em, point, asc, desc, cap; float ascr; int nv; int vpoint[9]; int voff[9]; } rsFontInfo_t;",
			  "static const rsFontInfo_t rsFontInfo[] = {"]
	total_px = 0
	for name, fname, size, variants, track in FONTS:
		path = os.path.join(SRC, fname)
		info = None
		vpoints, voffs = [], []
		for k in (size,) + tuple(variants):
			atlas, glyphs, asc, desc, cap = raster(path, k, track)
			# rs_caps é o rs_disp com espaçamento: mesmo desenho, mesma posição no atlas, mesma imagem
			shared = "rs_disp" if name == "rs_caps" else name
			img = "fonts/rs/%s_%d.png" % (shared, k)
			if shared == name:
				total_px += atlas.size[0] * atlas.size[1]
			if shared == name:
				atlas.convert("RGBA").save(os.path.join(PK3, img))  # o leitor de PNG do jogo só aceita RGB e RGBA
			if k == size:
				info = (asc + desc, asc, desc, cap)
			# linha de base medida como o motor faz (altura - descendente/2), por tamanho
			base_ratio = ((round(asc + desc / 2)) - (desc >> 1)) / k
			vpoints.append(asc + desc)
			voffs.append((round(asc + desc / 2)) - (desc >> 1))
			for b in BUCKETS:
				base = "%s_a%d" % (name, b)
				nm = base if k == size else "%s_sharp%d" % (base, variants.index(k) + 1)
				with open(os.path.join(PK3, "fonts", nm + ".fontdat"), "wb") as f:
					f.write(fontdat(glyphs, asc, desc, b / 100.0))
				shader += ["fonts/%s" % nm, "{", "\tnopicmip", "\tnomipmaps", "\tnoTC", "\t{",
						   "\t\tmap %s" % img, "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA",
						   "\t\trgbGen vertex", "\t\talphaGen vertex", "\t}", "}", ""]
		if name in BIG:
			k = BIG[name]
			atlas, glyphs, asc, desc, cap = raster(path, k, track)
			img = "fonts/rs/%s_%d.png" % (name, k)
			total_px += atlas.size[0] * atlas.size[1]
			atlas.convert("RGBA").save(os.path.join(PK3, img))
			with open(os.path.join(PK3, "fonts", "%s_a100_big.fontdat" % name), "wb") as f:
				f.write(fontdat(glyphs, asc, desc, 1.0))
			shader += ["fonts/%s_a100_big" % name, "{", "\tnopicmip", "\tnomipmaps", "\tnoTC", "\t{",
					   "\t\tmap %s" % img, "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA",
					   "\t\trgbGen vertex", "\t\talphaGen vertex", "\t}", "}", ""]
		header.append('\t{ "%s", %d, %d, %d, %d, %d, %.4ff, %d, { %s }, { %s } },' % ((name, size) + info + (base_ratio, len(vpoints),
					  ", ".join(str(v) for v in vpoints), ", ".join(str(v) for v in voffs))))
		print("%-9s base %2dpx: pointSize %d, asc %d, desc %d, maiúscula %d" % ((name, size) + info))
	header += ["};", "",
			   "// 1.3.3, para rs_draw.c: tamanho do em de cada imagem (base, _sharpN e _big), altura da maiúscula em",
			   "// milésimos do em e avanço exato de cada letra (32 a 255) em milésimos do em",
			   "#define RS_GLYPH_SIZES 10",
			   "typedef struct { const char *name; int num, px[RS_GLYPH_SIZES], cap; short adv[224]; } rsGlyphInfo_t;",
			   "static const rsGlyphInfo_t rsGlyphInfo[] = {"]
	for name, fname, size, variants, track in FONTS:
		if name not in BIG:
			continue
		path = os.path.join(SRC, fname)
		px = (size,) + tuple(variants) + (BIG[name],)
		adv = [round(advance(path, c, 1000)) if c in CHARS else 0 for c in range(32, 256)]
		from fontTools.ttLib import TTFont
		tt = TTFont(path)
		header.append('\t{ "%s", %d, { %s }, %d,\n\t\t{ %s } },' % (name, len(px), ", ".join(map(str, px)),
					  round(tt["OS/2"].sCapHeight * 1000 / tt["head"].unitsPerEm), ", ".join(map(str, adv))))
	header += ["};", ""]
	with open(os.path.join(PK3, "shaders", "rs_fonts.shader"), "w", newline="\r\n") as f:
		f.write("\n".join(shader))
	with open(os.path.join(ROOT, "codemp", "ui", "rs_fonts.h"), "w", encoding="utf-8") as f:
		f.write("\n".join(header))
	print("imagens: %.1f megapixels no total (~%d MB na placa de vídeo)" % (total_px / 1e6, total_px * 4 / 2 ** 20))


if __name__ == "__main__":
	main()
