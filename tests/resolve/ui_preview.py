#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: desenha a prévia de um menu a partir do arquivo gerado por rs_ui_preview.

Cada linha "Q x y w h s0 t0 s1 t1 r g b a shader" é um retângulo na tela virtual
640x480, com a parte da imagem (s, t) e a cor, como o jogo manda para a placa de vídeo.
As imagens vêm do pk3 (shaders/*.shader dizem qual arquivo cada nome usa). As fotos de
mapa (levelshots) não estão no pk3: no lugar entra uma cena falsa.

Uso: python3 ui_preview.py <pk3> <arquivo.dump> <saída.png> <largura> <altura> [fundo.png]
"""
import os
import re
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

pk3, dump, out = sys.argv[1], sys.argv[2], sys.argv[3]
W, H = int(sys.argv[4]), int(sys.argv[5])
bgfile = sys.argv[6] if len(sys.argv) > 6 else None

# nome do shader -> arquivo de imagem
shmap = {}
additive = set()	# mistura GL_ONE GL_ONE (brilhos)
for fn in os.listdir(os.path.join(pk3, "shaders")):
	txt = open(os.path.join(pk3, "shaders", fn), encoding="latin-1").read()
	for m in re.finditer(r"^(\S+)\s*\r?\n\{(.*?)\r?\n\}", txt, re.M | re.S):
		img = re.search(r"(?:clampmap|map)\s+(\S+)", m.group(2))
		if img:
			shmap[m.group(1).lower()] = img.group(1)
		if re.search(r"blendFunc\s+GL_ONE\s+GL_ONE", m.group(2)):
			additive.add(m.group(1).lower())

cache = {}


def fake_levelshot():
	im = Image.new("RGB", (1024, 768))
	d = ImageDraw.Draw(im)
	for y in range(768):
		t = y / 768
		d.line([(0, y), (1024, y)], fill=(int(60 - 40 * t), int(70 - 45 * t), int(85 - 55 * t)))
	import random
	r = random.Random(4)
	for i in range(14):
		x = r.randint(-50, 1000)
		w = r.randint(40, 180)
		h = r.randint(200, 640)
		d.rectangle([x, 768 - h, x + w, 768], fill=(18 + i, 20 + i, 24 + i))
	d.ellipse([560, 60, 900, 330], fill=(120, 130, 140))
	return im.filter(ImageFilter.GaussianBlur(6)).convert("RGBA")


def texture(name):
	name = name.lower()
	if name in cache:
		return cache[name]
	im = None
	if name == "white":
		im = Image.new("RGBA", (4, 4), (255, 255, 255, 255))
	elif name.startswith("levelshots/"):
		im = Image.open(bgfile).convert("RGBA") if bgfile else fake_levelshot()
	else:
		path = shmap.get(name, name + ".png")
		full = os.path.join(pk3, path)
		if not os.path.exists(full) and os.path.exists(os.path.join(pk3, name + ".jpg")):
			full = os.path.join(pk3, name + ".jpg")
		if os.path.exists(full):
			im = Image.open(full).convert("RGBA")
	if im is None:	# imagem do jogo original (fora do pk3): quadro cinza translúcido
		im = Image.new("RGBA", (4, 4), (128, 128, 128, 60))
	cache[name] = im
	return im


canvas = Image.new("RGBA", (W, H), (0, 0, 0, 255))
sx, sy = W / 640.0, H / 480.0
for line in open(dump):
	p = line.split()
	if not p or p[0] != "Q" or len(p) < 14:
		continue
	x, y, w, h, s0, t0, s1, t1, r, g, b, a = map(float, p[1:13])
	tex = texture(p[13])
	X0, Y0 = round(x * sx), round(y * sy)
	X1, Y1 = round((x + w) * sx), round((y + h) * sy)
	tw, th = X1 - X0, Y1 - Y0
	if tw <= 0 or th <= 0 or a <= 0.003:
		continue
	if s0 == s1 and t0 == t1:
		s0, t0, s1, t1 = 0, 0, 1, 1
	iw, ih = tex.size
	flipx, flipy = s1 < s0, t1 < t0
	box = (min(s0, s1) * iw, min(t0, t1) * ih, max(s0, s1) * iw, max(t0, t1) * ih)
	if box[2] - box[0] < 0.5 or box[3] - box[1] < 0.5:
		continue
	part = tex.resize((tw, th), Image.BILINEAR, box=box)
	if flipx:
		part = part.transpose(Image.FLIP_LEFT_RIGHT)
	if flipy:
		part = part.transpose(Image.FLIP_TOP_BOTTOM)
	rr, gg, bb, aa = part.split()
	rr = rr.point(lambda v: int(v * r))
	gg = gg.point(lambda v: int(v * g))
	bb = bb.point(lambda v: int(v * b))
	aa = aa.point(lambda v: int(v * min(1.0, a)))
	part = Image.merge("RGBA", (rr, gg, bb, aa))
	layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
	# recorta o que sai da tela
	ox, oy = X0, Y0
	if ox < 0 or oy < 0 or ox + tw > W or oy + th > H:
		cx0, cy0 = max(0, -ox), max(0, -oy)
		cx1, cy1 = min(tw, W - ox), min(th, H - oy)
		if cx1 <= cx0 or cy1 <= cy0:
			continue
		part = part.crop((cx0, cy0, cx1, cy1))
		ox, oy = ox + cx0, oy + cy0
	if p[13].lower() in additive:
		spot = canvas.crop((ox, oy, ox + part.width, oy + part.height)).convert("RGB")
		canvas.paste(ImageChops.add(spot, part.convert("RGB")), (ox, oy))
		continue
	canvas.alpha_composite(part, (ox, oy))
canvas.convert("RGB").save(out)
print("ok", out)
