#!/usr/bin/env python3
"""
RESOLVE — prévia da abertura só com a marca (emblema e RESOLVE no centro).

Só prévia: grava art/out/splash_logo_preview.png (1920x1080) e não mexe no pk3.
Para virar a abertura de verdade: --pk3 grava também pk3/menu/splash.jpg (2048x1024).
"""
import os
import sys

import cairo
import cv2
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 1920, 1080
INK = (0.043, 0.059, 0.078)
CYAN = (0.247, 0.878, 1.0)
WHITE = (0.949, 0.965, 0.980)
RED = (1.0, 0.231, 0.306)


def spaced_width(c, text, gap):
	return sum(c.text_extents(ch).x_advance + gap for ch in text) - gap


def spaced(c, cx, y, text, gap):
	x = cx - spaced_width(c, text, gap) / 2
	for ch in text:
		c.move_to(x, y)
		c.show_text(ch)
		x += c.text_extents(ch).x_advance + gap


def layer():
	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
	return s, cairo.Context(s)


def to_rgb(s):
	s.flush()
	a = np.ndarray((H, W, 4), np.uint8, s.get_data()).astype(np.float32) / 255.0
	return a[..., [2, 1, 0]], a[..., 3:4]	# BGRA pré-multiplicado


def blur(img, sigma):
	small = cv2.resize(img, (W // 4, H // 4), interpolation=cv2.INTER_AREA)
	small = cv2.GaussianBlur(small, (0, 0), sigma / 4)
	return cv2.resize(small, (W, H), interpolation=cv2.INTER_LINEAR)


def main():
	cx, cy = W / 2, 430
	# fundo: tinta com um brilho frio no centro e vinheta
	yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
	d = np.sqrt(((xx - cx) / (W * 0.55)) ** 2 + ((yy - cy * 1.1) / (H * 0.62)) ** 2)
	glow = np.clip(1.0 - d, 0, 1) ** 1.8
	bg = np.zeros((H, W, 3), np.float32) + np.array(INK, np.float32)
	bg += glow[..., None] * np.array([0.025, 0.06, 0.09], np.float32)
	rng = np.random.default_rng(7)
	bg += rng.normal(0, 0.006, (H, W, 1)).astype(np.float32)	# grão leve, evita faixas no degradê

	# lâmina horizontal atrás do emblema: núcleo branco, borda ciano, brilho largo
	s, c = layer()
	for half, alpha in ((5.0, 1.0),):
		g = cairo.LinearGradient(cx - 860, 0, cx + 860, 0)
		g.add_color_stop_rgba(0.0, *CYAN, 0.0)
		g.add_color_stop_rgba(0.3, *CYAN, 0.55)
		g.add_color_stop_rgba(0.5, *CYAN, 1.0)
		g.add_color_stop_rgba(0.7, *CYAN, 0.55)
		g.add_color_stop_rgba(1.0, *CYAN, 0.0)
		c.set_source(g)
		c.rectangle(cx - 860, cy - half, 1720, half * 2)
		c.fill()
	blade, ba = to_rgb(s)
	img = bg + blur(blade, 60) * 0.55 + blur(blade, 14) * 0.6 + blade * 0.7
	# núcleo branco fino, que esmaece suave até as pontas
	s, c = layer()
	g = cairo.LinearGradient(cx - 760, 0, cx + 760, 0)
	g.add_color_stop_rgba(0.0, 0.85, 0.97, 1.0, 0.0)
	g.add_color_stop_rgba(0.5, 0.85, 0.97, 1.0, 1.0)
	g.add_color_stop_rgba(1.0, 0.85, 0.97, 1.0, 0.0)
	c.set_source(g)
	c.rectangle(cx - 760, cy - 1.8, 1520, 3.6)
	c.fill()
	core, _ = to_rgb(s)
	img += core

	# poeira de luz: poucas brasas ciano e vermelhas, desfocadas
	s, c = layer()
	for _ in range(70):
		x, y = rng.uniform(0, W), rng.uniform(0, H)
		r = rng.uniform(1.0, 3.2)
		col = CYAN if rng.random() < 0.7 else RED
		c.set_source_rgba(*col, rng.uniform(0.25, 0.7))
		c.arc(x, y, r, 0, 6.2832)
		c.fill()
	dust, _ = to_rgb(s)
	img += blur(dust, 6) * 1.4 + dust * 0.5

	# emblema: losango ciano, losango vermelho, faixa branca (como nos menus)
	s, c = layer()
	r = 128
	c.set_source_rgba(*INK, 1)
	c.move_to(cx, cy - r - 10); c.line_to(cx + r + 10, cy); c.line_to(cx, cy + r + 10); c.line_to(cx - r - 10, cy); c.close_path()
	c.fill()
	c.set_line_width(13)
	c.set_source_rgba(*CYAN, 1)
	c.move_to(cx, cy - r + 10); c.line_to(cx + r - 10, cy); c.line_to(cx, cy + r - 10); c.line_to(cx - r + 10, cy); c.close_path()
	c.stroke()
	k = r * 0.6
	c.set_source_rgba(*RED, 1)
	c.move_to(cx, cy - k); c.line_to(cx + k, cy); c.line_to(cx, cy + k); c.line_to(cx - k, cy); c.close_path()
	c.fill()
	c.set_source_rgba(*WHITE, 1)
	sl = 20
	c.move_to(cx - r * 1.18 + sl, cy - 9); c.line_to(cx + r * 1.18, cy - 9); c.line_to(cx + r * 1.18 - sl, cy + 9)
	c.line_to(cx - r * 1.18, cy + 9); c.close_path()
	c.fill()
	em, ea = to_rgb(s)
	img += blur(em * np.array([0.3, 0.8, 1.0], np.float32), 30) * 0.35	# halo leve
	img = img * (1 - ea) + em

	# textos
	s, c = layer()
	c.select_font_face("Rajdhani", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
	c.set_font_size(150)
	c.set_source_rgba(*WHITE, 1)
	spaced(c, cx, 730, "RESOLVE", 26)
	c.select_font_face("Rajdhani SemiBold")
	c.set_font_size(30)
	c.set_source_rgba(*CYAN, 0.95)
	spaced(c, cx, 790, "TIMED SABER COMBAT", 12)
	c.set_source_rgba(*WHITE, 0.16)
	c.rectangle(cx - 180, 836, 360, 1.5)
	c.fill()
	c.set_font_size(24)
	c.set_source_rgba(*WHITE, 0.5)
	spaced(c, cx, 880, "STAR WARS \u00b7 JEDI ACADEMY", 9)
	c.select_font_face("JetBrains Mono")
	c.set_font_size(18)
	c.set_source_rgba(*WHITE, 0.3)
	spaced(c, cx, 1030, "OPENJK", 6)
	tx, ta = to_rgb(s)
	img = img * (1 - ta) + tx

	# vinheta
	v = np.clip(1.0 - 0.55 * np.clip(np.sqrt(((xx - cx) / (W * 0.7)) ** 2 + ((yy - H / 2) / (H * 0.75)) ** 2) - 0.35, 0, 1), 0, 1)
	img *= v[..., None]

	out = Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8), "RGB")
	os.makedirs(os.path.join(HERE, "out"), exist_ok=True)
	prev = os.path.join(HERE, "out", "splash_logo_preview.png")
	out.save(prev)
	print("prévia:", prev)
	if "--pk3" in sys.argv:
		dest = os.path.join(HERE, "..", "pk3", "menu", "splash.jpg")
		out.resize((2048, 1024), Image.LANCZOS).save(dest, quality=92, subsampling=0)
		print("pk3:", os.path.normpath(dest))


if __name__ == "__main__":
	main()
