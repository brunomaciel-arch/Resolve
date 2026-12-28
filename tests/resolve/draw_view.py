#!/usr/bin/env python3
"""
RESOLVE — monta a tela a partir do que os testes mandaram desenhar
(tests/resolve/rs_draw_fake.inc), com as imagens do pk3, como a placa de vídeo faria.

Uso: draw_view.py <arquivo do dump> <pasta de saída> [fundo.jpg]
RS_EXTRA=<pasta>: imagens que no jogo vêm do pacote base (fotos dos mapas, por exemplo).
O dump tem linhas "SCENE <nome> <largura> <altura> [fundo]" e, depois de "FRAME", os desenhos.
"""
import math
import os
import re
import sys

import cv2
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PK3 = os.environ.get("RS_PK3", os.path.join(ROOT, "resolve-assets", "pk3"))


def shaders():
	table = {}
	folder = os.path.join(PK3, "shaders")
	for f in sorted(os.listdir(folder)):
		text = open(os.path.join(folder, f), encoding="latin1").read()
		for m in re.finditer(r"^(\S+)\s*\n\{(.*?)^\}", text, re.M | re.S):
			img = re.search(r"(?:clamp)?map\s+(\S+\.(?:png|jpg|tga))", m.group(2))
			if img:
				table[m.group(1)] = (img.group(1), "GL_ONE\n" in m.group(2).replace("\r", "").replace(" \n", "\n"))
	return table


SH = shaders()
cache = {}


def image(name):
	if name not in cache:
		if name == "white":
			cache[name] = ([np.full((4, 4, 4), 255, np.uint8)], False)
		else:
			path, add = SH.get(name, (name, False))
			im = None
			for full in (os.path.join(base, path + ext) for base in (PK3, os.environ.get("RS_EXTRA")) if base for ext in ("", ".png", ".jpg")):
				im = cv2.imread(full, cv2.IMREAD_UNCHANGED) if os.path.isfile(full) else None
				if im is not None:
					break
			if im is None:
				print("sem imagem:", name)
				im = np.zeros((4, 4, 4), np.uint8)
			if im.ndim == 2:
				im = cv2.cvtColor(im, cv2.COLOR_GRAY2BGRA)
			if im.shape[2] == 3:
				im = cv2.cvtColor(im, cv2.COLOR_BGR2BGRA)
			mips = [im]
			while "nomipmaps" not in name and min(mips[-1].shape[:2]) > 4 and not name.startswith("fonts/"):
				mips.append(cv2.resize(mips[-1], (mips[-1].shape[1] // 2, mips[-1].shape[0] // 2), interpolation=cv2.INTER_AREA))
			cache[name] = (mips, add)
	return cache[name]


def quad(dst, corners, st, col, name):
	"""corners: 4 pontos em pixels (sup. esq., sup. dir., inf. esq., inf. dir.)"""
	h, w = dst.shape[:2]
	c = np.float32(corners)
	x0, y0 = np.floor(c.min(0)).astype(int) - 1
	x1, y1 = np.ceil(c.max(0)).astype(int) + 1
	x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, w), min(y1, h)
	if x1 <= x0 or y1 <= y0:
		return
	mips, add = image(name)
	s1, t1, s2, t2 = st
	lenx = max(np.linalg.norm(c[1] - c[0]), 1e-3)
	leny = max(np.linalg.norm(c[2] - c[0]), 1e-3)
	k = max(abs(s2 - s1) * mips[0].shape[1] / lenx, abs(t2 - t1) * mips[0].shape[0] / leny)
	im = mips[min(len(mips) - 1, max(0, int(round(math.log2(max(k, 1))))))]
	ih, iw = im.shape[:2]
	src = np.float32([[s1 * iw - .5, t1 * ih - .5], [s2 * iw - .5, t1 * ih - .5], [s1 * iw - .5, t2 * ih - .5]])
	m = cv2.getAffineTransform(np.float32(c[:3] - [x0 + .5, y0 + .5]), src)
	yy, xx = np.mgrid[0:y1 - y0, 0:x1 - x0].astype(np.float32)
	mx = m[0, 0] * xx + m[0, 1] * yy + m[0, 2]
	my = m[1, 0] * xx + m[1, 1] * yy + m[1, 2]
	tex = cv2.remap(im, mx.astype(np.float32), my.astype(np.float32), cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE).astype(np.float32)
	eps = 1e-3
	lo, hi = sorted((s1, s2))
	lt, ht = sorted((t1, t2))
	u, v = (mx + .5) / iw, (my + .5) / ih
	inside = (u >= lo - eps * 0) & (u < hi + 1e-6) & (v >= lt) & (v < ht + 1e-6)
	a = tex[..., 3:] / 255.0 * col[3] * inside[..., None]
	rgb = tex[..., :3] * np.float32([col[2], col[1], col[0]])
	roi = dst[y0:y1, x0:x1]
	if add:
		roi[:] = np.minimum(roi + rgb * a, 255)
	else:
		roi[:] = roi * (1 - a) + rgb * a


def scene(items, w, h, bg):
	if bg and os.path.exists(bg):
		im = cv2.resize(cv2.imread(bg), (w, h), interpolation=cv2.INTER_AREA).astype(np.float32)
	else:
		im = np.zeros((h, w, 3), np.float32)
		im[:] = np.linspace(70, 38, h)[:, None, None] * np.float32([1.0, .92, .86])
	sx, sy = w / 640.0, h / 480.0
	for it in items:
		if it[0] == "S":
			x, y, ww, hh, s1, t1, s2, t2, r, g, b, a = map(float, it[1:13])
			x, y, ww, hh = x * sx, y * sy, ww * sx, hh * sy
			quad(im, [[x, y], [x + ww, y], [x, y + hh], [x + ww, y + hh]], (s1, t1, s2, t2), (r, g, b, a), it[13])
		else:
			x, y, ww, hh, s1, t1, s2, t2, ang, r, g, b, a = map(float, it[1:14])
			co, si = math.cos(math.radians(ang)), math.sin(math.radians(ang))
			pts = [[(x + px * ww * co - py * hh * si) * sx, (y + px * ww * si + py * hh * co) * sy] for px, py in ((-.5, -.5), (.5, -.5), (-.5, .5), (.5, .5))]
			quad(im, pts, (s1, t1, s2, t2), (r, g, b, a), it[14])
	return im.clip(0, 255).astype(np.uint8)


def main():
	out = sys.argv[2]
	os.makedirs(out, exist_ok=True)
	cur, rec = None, []
	scenes = []
	for line in open(sys.argv[1], encoding="utf-8"):
		p = line.rstrip("\n").split(" ")
		if p[0] == "SCENE":
			cur = {"name": p[1], "w": int(p[2]), "h": int(p[3]), "bg": p[4] if len(p) > 4 else None, "items": None}
			scenes.append(cur)
		elif p[0] == "FRAME":
			cur["items"] = []
		elif cur and cur["items"] is not None and p[0] in "SR":
			cur["items"].append(p)
	for s in scenes:
		im = scene(s["items"] or [], s["w"], s["h"], sys.argv[3] if len(sys.argv) > 3 else s["bg"])
		name = os.path.join(out, s["name"] + ".png")
		cv2.imwrite(name, im)
		rec.append("%s (%d desenhos)" % (name, len(s["items"] or [])))
	print("\n".join(rec))


if __name__ == "__main__":
	main()
