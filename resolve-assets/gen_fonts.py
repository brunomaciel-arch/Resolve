#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: gera as fontes da interface nova no formato do jogo (.fontdat + imagem).

O desenho é do próprio Resolve (codemp/ui/rs_draw.c), letra a letra, com o avanço exato e sem
esticar em nenhuma proporção de tela. Cada tamanho é uma imagem; conjunto Latin-1 (português).

Saída em resolve-assets/pk3: fonts/rs/*.fontdat e *.png, shaders/rs_fonts.shader
e codemp/ui/rs_fonts.h (tamanhos e avanços para o código).

Uso: python3 resolve-assets/gen_fonts.py
"""
import os
import shutil
import struct

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "fonts", "src")
PK3 = os.path.join(HERE, "pk3")
ROOT = os.path.dirname(HERE)

# Uma imagem por tamanho do em, em pixels da tela. O desenho (codemp/ui/rs_draw.c) usa a menor
# que seja do tamanho pedido ou maior; com passos de ~20%, a letra sempre sai um pouco reduzida
# e nunca ampliada: nítida de 480 linhas a 4K.
TEXT_SIZES = (12, 14, 16, 18, 21, 25, 30, 36, 44, 56)
DISP_SIZES = (10, 16, 19, 23, 28, 34, 42, 56, 84, 112)
FONTS = [
	("rs_disp", "rajdhani-latin-600-normal.ttf", DISP_SIZES),
	("rs_dispb", "rajdhani-latin-700-normal.ttf", DISP_SIZES + (180,)),
	("rs_text", "inter-latin-400-normal.ttf", TEXT_SIZES),
	("rs_textb", "inter-latin-600-normal.ttf", TEXT_SIZES),
	("rs_mono", "jetbrains-mono-latin-400-normal.ttf", (12, 14, 16, 19, 23, 28, 34, 44, 56)),
]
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


def raster(path, size):
	"""desenha os glifos num atlas; devolve (imagem, {código: métricas}, asc, desc, cap)"""
	font = ImageFont.truetype(path, size)
	asc, desc = font.getmetrics()
	cap = -font.getbbox("H", anchor="ls")[1]
	glyphs = {}
	for c in CHARS:
		ch = bytes([c]).decode("latin-1")
		adv = advance(path, c, size)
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


def fontdat(glyphs, asc, desc):
	out = bytearray()
	for c in range(256):
		g = glyphs.get(c)
		if g is None:
			out += struct.pack("<hhhhiffff", 0, 0, 0, 0, 0, 0, 0, 0, 0)
			continue
		out += struct.pack("<hhhhiffff",
						   g["w"], g["h"], max(1, round(g["adv"])), g["off"],
						   g["base"], g["s"], g["t"], g["s2"], g["t2"])
	point = asc + desc
	height = round(asc + desc / 2)
	out += struct.pack("<hhhhh", point, height, asc, desc, 0)
	out += b"\0\0"  # sizeof(dfontdat_t) é 7180 (alinhamento de 4)
	assert len(out) == 7180
	return bytes(out)


def main():
	folder = os.path.join(PK3, "fonts")
	shutil.rmtree(os.path.join(folder, "rs"), ignore_errors=True)	# a pasta licencas (OFL) fica
	os.makedirs(os.path.join(folder, "rs"))
	os.makedirs(os.path.join(PK3, "shaders"), exist_ok=True)
	shader = ["// RESOLVE: gerado por resolve-assets/gen_fonts.py. Uma imagem por tamanho (so ASCII: o leitor de shaders do jogo).", ""]
	most = max(len(sizes) for _, _, sizes in FONTS)
	header = ["// RESOLVE: gerado por resolve-assets/gen_fonts.py — não editar à mão.", "#pragma once", "",
			  "// tamanho do em de cada imagem, altura da maiúscula em milésimos do em e avanço exato de cada letra (32 a 255)",
			  "#define RS_GLYPH_SIZES %d" % most,
			  "typedef struct { const char *name; int num, px[RS_GLYPH_SIZES], cap; short adv[224]; } rsGlyphInfo_t;",
			  "static const rsGlyphInfo_t rsGlyphInfo[] = {"]
	total_px = 0
	from fontTools.ttLib import TTFont
	for name, fname, sizes in FONTS:
		path = os.path.join(SRC, fname)
		for k in sizes:
			atlas, glyphs, asc, desc, cap = raster(path, k)
			file = "fonts/rs/%s_%d" % (name, k)
			total_px += atlas.size[0] * atlas.size[1]
			atlas.convert("RGBA").save(os.path.join(PK3, file + ".png"))	# o leitor de PNG do jogo só aceita RGB e RGBA
			with open(os.path.join(PK3, file + ".fontdat"), "wb") as f:
				f.write(fontdat(glyphs, asc, desc))
			shader += [file, "{", "\tnopicmip", "\tnomipmaps", "\tnoTC", "\t{", "\t\tmap %s.png" % file, "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA",
					   "\t\trgbGen vertex", "\t\talphaGen vertex", "\t}", "}", ""]
		adv = [round(advance(path, c, 1000)) if c in CHARS else 0 for c in range(32, 256)]
		tt = TTFont(path)
		header.append('\t{ "%s", %d, { %s }, %d,\n\t\t{ %s } },' % (name, len(sizes), ", ".join(map(str, sizes)),
					  round(tt["OS/2"].sCapHeight * 1000 / tt["head"].unitsPerEm), ", ".join(map(str, adv))))
	header += ["};", ""]
	with open(os.path.join(PK3, "shaders", "rs_fonts.shader"), "w", newline="\r\n") as f:
		f.write("\n".join(shader))
	with open(os.path.join(ROOT, "codemp", "ui", "rs_fonts.h"), "w", encoding="utf-8") as f:
		f.write("\n".join(header))
	print("imagens: %.1f megapixels no total (~%d MB na placa de vídeo, se todas forem usadas)" % (total_px / 1e6, total_px * 4 / 2 ** 20))


if __name__ == "__main__":
	main()
