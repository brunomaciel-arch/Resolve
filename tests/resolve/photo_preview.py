#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE 1.0.4: prévia do Photo mode a partir do dump do rs_photo_test, desenhada por cima
de uma imagem do jogo. Faz as misturas dos filtros como a placa de vídeo faria
(multiplicar, somar, 2x), repete o grão e cola o resto com transparência.

Uso: python3 photo_preview.py <pk3> <dump> <fundo.png> <pasta de saída> [largura altura]
Grava uma imagem por cena do dump (SCENE <nome>).
"""
import os
import re
import sys

import numpy as np
from PIL import Image

pk3, dump, bgfile, outdir = sys.argv[1:5]
W, H = (int(sys.argv[5]), int(sys.argv[6])) if len(sys.argv) > 6 else (1920, 1080)
os.makedirs(outdir, exist_ok=True)

shmap = {}
for fn in os.listdir(os.path.join(pk3, "shaders")):
	txt = open(os.path.join(pk3, "shaders", fn), encoding="latin-1").read()
	for m in re.finditer(r"^(\S+)\s*\r?\n\{(.*?)\r?\n\}", txt, re.M | re.S):
		img = re.search(r"(?:clampmap|map)\s+(\S+)", m.group(2))
		if img:
			shmap[m.group(1).lower()] = img.group(1)
cache = {}


def texture(name):
	name = name.lower()
	if name in cache:
		return cache[name]
	im = None
	if name == "white":
		im = Image.new("RGBA", (4, 4), (255, 255, 255, 255))
	else:
		path = shmap.get(name, name + ".png")
		full = os.path.join(pk3, path)
		if os.path.exists(full):
			im = Image.open(full).convert("RGBA")
	if im is None:
		im = Image.new("RGBA", (4, 4), (128, 128, 128, 60))
	arr = np.asarray(im).astype(np.float32) / 255.0
	cache[name] = arr
	return arr


def sample(tex, s0, t0, s1, t1, tw, th, repeat):
	"""a parte (s, t) da textura esticada para tw x th; com repeat, as coordenadas dão a volta"""
	ih, iw = tex.shape[:2]
	xs = s0 + (np.arange(tw) + 0.5) / tw * (s1 - s0)
	ys = t0 + (np.arange(th) + 0.5) / th * (t1 - t0)
	if repeat:
		xi = (np.floor(xs * iw).astype(int)) % iw
		yi = (np.floor(ys * ih).astype(int)) % ih
	else:
		xi = np.clip((xs * iw).astype(int), 0, iw - 1)
		yi = np.clip((ys * ih).astype(int), 0, ih - 1)
	return tex[yi][:, xi]


def render(lines, out):
	bg = Image.open(bgfile).convert("RGB").resize((W, H), Image.LANCZOS)
	canvas = np.asarray(bg).astype(np.float32) / 255.0
	sx, sy = W / 640.0, H / 480.0
	for p in lines:
		x, y, w, h, s0, t0, s1, t1, r, g, b, a = map(float, p[1:13])
		sh = p[13].lower()
		X0, Y0 = max(0, round(x * sx)), max(0, round(y * sy))
		X1, Y1 = min(W, round((x + w) * sx)), min(H, round((y + h) * sy))
		if X1 <= X0 or Y1 <= Y0:
			continue
		region = canvas[Y0:Y1, X0:X1]
		col = np.array([r, g, b], dtype=np.float32)
		if sh == "gfx/rs/photo_mul":
			region *= col
		elif sh == "gfx/rs/photo_add":
			region += col
		elif sh == "gfx/rs/photo_dbl":
			region[:] = 2.0 * region * col
		else:
			if a <= 0.003:
				continue
			if s0 == s1 and t0 == t1:
				s0, t0, s1, t1 = 0, 0, 1, 1
			tex = texture(sh)
			part = sample(tex, s0, t0, s1, t1, X1 - X0, Y1 - Y0, sh == "gfx/rs/photo_grain")
			rgb = part[..., :3] * col
			al = part[..., 3:4] * min(1.0, a)
			region[:] = region * (1 - al) + rgb * al
		np.clip(region, 0, 1, out=region)
	Image.fromarray((canvas * 255 + 0.5).astype(np.uint8)).save(out)
	print("ok", out)


scenes, cur, name = [], [], None
for line in open(dump, encoding="latin-1"):
	if line.startswith("SCENE"):
		if name:
			scenes.append((name, cur))
		name, cur = line.split(None, 1)[1].strip(), []
	elif line.startswith(("Q ", "S ")):
		cur.append(line.split())
if name:
	scenes.append((name, cur))
for i, (n, ls) in enumerate(scenes):
	render(ls, os.path.join(outdir, "photo_%d_%s.png" % (i + 1, re.sub(r"\W+", "_", n))))
