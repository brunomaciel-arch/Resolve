#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: arte da tela de carregamento — o Jedi do Bruno (jedi_siegfried) bloqueando o golpe
de um Sith, num templo antigo tomado de névoa. Linguagem visual inspirada em ABSOLVER:
silhuetas fortes, névoa pintada, facetas de baixo polígono, partículas em primeiro plano.

Tudo desenhado por código (cairo + numpy + OpenCV), sem imagens de terceiros.

Uso: python3 resolve-assets/art/gen_duel_art.py [--preview]
Saídas:
  resolve-assets/art/out/resolve_duel_4k.png       3840x2160 (arte final)
  resolve-assets/pk3/gfx/rs/load/duel.jpg          2048x2048 anamórfica (o motor usa potências de 2)
"""
import math
import os
import sys

import cairo
import cv2
import numpy as np
from scipy.spatial import Delaunay

HERE = os.path.dirname(os.path.abspath(__file__))
OUTDIR = os.path.join(HERE, "out")
PK3 = os.path.join(HERE, "..", "pk3", "gfx", "rs", "load")

PREVIEW = "--preview" in sys.argv
W0, H0 = 3840, 2160
SC = 0.5 if PREVIEW else 1.0
W, H = int(W0 * SC), int(H0 * SC)
rng = np.random.default_rng(7)

# ---------------------------------------------------------------- utilidades

def P(x, y):
	return (x * SC, y * SC)


def catmull(c, pts, closed=True, tension=0.5):
	"""caminho suave que passa por todos os pontos (Catmull-Rom convertido para Bézier)"""
	pts = [P(*p) for p in pts]
	n = len(pts)
	if n < 3:
		c.move_to(*pts[0])
		for p in pts[1:]:
			c.line_to(*p)
		return
	c.move_to(*pts[0])
	rng_ = range(n) if closed else range(n - 1)
	for i in rng_:
		p0 = pts[(i - 1) % n] if closed or i > 0 else pts[0]
		p1 = pts[i]
		p2 = pts[(i + 1) % n]
		p3 = pts[(i + 2) % n] if closed or i + 2 < n else pts[-1]
		t = tension / 3 * 2
		c1 = (p1[0] + (p2[0] - p0[0]) * t / 2, p1[1] + (p2[1] - p0[1]) * t / 2)
		c2 = (p2[0] - (p3[0] - p1[0]) * t / 2, p2[1] - (p3[1] - p1[1]) * t / 2)
		c.curve_to(c1[0], c1[1], c2[0], c2[1], p2[0], p2[1])
	if closed:
		c.close_path()


def poly(c, pts):
	pts = [P(*p) for p in pts]
	c.move_to(*pts[0])
	for p in pts[1:]:
		c.line_to(*p)
	c.close_path()


def limb(a, b, ra, rb, bulge=0.0, side=1):
	"""contorno de um membro de a até b, com raios ra/rb e músculo (bulge) de um lado"""
	ax, ay = a
	bx, by = b
	dx, dy = bx - ax, by - ay
	L = math.hypot(dx, dy)
	ux, uy = dx / L, dy / L
	nx, ny = -uy, ux
	m = 0.4
	mx, my = ax + dx * m, ay + dy * m
	rm = (ra * (1 - m) + rb * m)
	b1 = rm * (1 + (bulge if side > 0 else 0.15 * bulge))
	b2 = rm * (1 + (bulge if side < 0 else 0.15 * bulge))
	return [
		(ax + nx * ra, ay + ny * ra), (mx + nx * b1, my + ny * b1), (bx + nx * rb, by + ny * rb),
		(bx + ux * rb * 0.6, by + uy * rb * 0.6),
		(bx - nx * rb, by - ny * rb), (mx - nx * b2, my - ny * b2), (ax - nx * ra, ay - ny * ra),
		(ax - ux * ra * 0.6, ay - uy * ra * 0.6),
	]


def noise(w, h, scale, octaves=5, seed=0):
	"""ruído fractal (valor) em uint8-friendly float32 0..1"""
	r = np.random.default_rng(seed)
	acc = np.zeros((h, w), np.float32)
	amp, tot = 1.0, 0.0
	s = scale
	for _ in range(octaves):
		gw, gh = max(2, int(w / s) + 2), max(2, int(h / s) + 2)
		g = r.random((gh, gw)).astype(np.float32)
		up = cv2.resize(g, (int(gw * s), int(gh * s)), interpolation=cv2.INTER_CUBIC)[:h, :w]
		acc += up * amp
		tot += amp
		amp *= 0.5
		s /= 2
	return acc / tot


def surf():
	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
	c = cairo.Context(s)
	c.set_antialias(cairo.ANTIALIAS_BEST)
	return s, c


def to_np(s):
	"""ARGB32 pré-multiplicado -> (rgb float 0..1 não pré-multiplicado, alpha)"""
	a = np.ndarray((H, W, 4), np.uint8, s.get_data()).astype(np.float32) / 255.0
	al = a[..., 3:4]
	rgb = a[..., [2, 1, 0]] / np.maximum(al, 1e-4)
	return np.clip(rgb, 0, 1), al[..., 0]


def hexc(h, k=1.0):
	h = h.lstrip("#")
	return tuple(int(h[i:i + 2], 16) / 255.0 * k for i in (0, 2, 4))


def blur(img, sigma):
	sigma *= SC
	k = int(sigma * 3) * 2 + 1
	return cv2.GaussianBlur(img, (k, k), sigma)


def soft_blur(img, sigma):
	"""desfoque largo feito em 1/4 da resolução"""
	h, w = img.shape[:2]
	small = cv2.resize(img, (w // 4, h // 4), interpolation=cv2.INTER_AREA)
	s = sigma * SC / 4
	k = int(s * 3) * 2 + 1
	small = cv2.GaussianBlur(small, (k, k), s)
	return cv2.resize(small, (w, h), interpolation=cv2.INTER_LINEAR)


# ---------------------------------------------------------------- cena

# lâminas (em coordenadas 3840x2160)
BLUE_HILT = ((1716, 958), (1782, 852))
CLASH = (1985, 476)
BLUE_TIP = None
RED_HILT = ((2432, 300), (2330, 340))
SITH_DX = 0
RED_TIP = None


def blade_geometry():
	global BLUE_TIP, RED_TIP
	(hx, hy), (ex, ey) = BLUE_HILT
	ux, uy = CLASH[0] - ex, CLASH[1] - ey
	L = math.hypot(ux, uy)
	ux, uy = ux / L, uy / L
	BLUE_TIP = (ex + ux * 900, ey + uy * 900)
	(hx, hy), (ex, ey) = RED_HILT
	vx, vy = CLASH[0] - ex, CLASH[1] - ey
	L = math.hypot(vx, vy)
	vx, vy = vx / L, vy / L
	RED_TIP = (CLASH[0] + vx * 190, CLASH[1] + vy * 190)


blade_geometry()

CYAN = np.array(hexc("#5fd8ff"), np.float32)
BLUE = np.array(hexc("#2f7dff"), np.float32)
RED = np.array(hexc("#ff2a3a"), np.float32)
CLASHC = np.array(hexc("#fff1d6"), np.float32)


def lights():
	"""campo de luz (cor) e direção média até as fontes, em cada pixel"""
	ys, xs = np.mgrid[0:H:4, 0:W:4].astype(np.float32)
	xs /= SC
	ys /= SC
	col = np.zeros(xs.shape + (3,), np.float32)
	dx = np.zeros(xs.shape, np.float32)
	dy = np.zeros(xs.shape, np.float32)

	def add_seg(a, b, color, power, radius, n=24):
		nonlocal col, dx, dy
		for i in range(n):
			t = (i + 0.5) / n
			px = a[0] + (b[0] - a[0]) * t
			py = a[1] + (b[1] - a[1]) * t
			ddx, ddy = px - xs, py - ys
			d2 = ddx * ddx + ddy * ddy
			inten = power / n / (1 + d2 / (radius * radius))
			col += inten[..., None] * color
			d = np.sqrt(d2) + 1
			dx += inten * ddx / d
			dy += inten * ddy / d

	add_seg(BLUE_HILT[1], BLUE_TIP, BLUE * 0.45 + CYAN * 0.55, 1.5, 300)
	add_seg(RED_HILT[1], RED_TIP, RED, 1.3, 280)
	add_seg((CLASH[0] - 10, CLASH[1]), (CLASH[0] + 10, CLASH[1]), CLASHC, 1.6, 230, 2)
	add_seg((2100, 980), (2240, 980), np.array(hexc("#9fb3aa"), np.float32), 0.9, 700, 2)
	# luz fria e difusa do céu, de cima e da esquerda
	sky = np.array(hexc("#6f8a8c"), np.float32) * 0.06
	col += sky
	dx += -0.02
	dy += -0.04
	L = np.sqrt(dx * dx + dy * dy) + 1e-4
	dx, dy = dx / L, dy / L
	up = lambda a: cv2.resize(a, (W, H), interpolation=cv2.INTER_LINEAR)
	return up(col), up(dx), up(dy)


# ---------------------------------------------------------------- fundo

def background():
	ys = np.linspace(0, 1, H, dtype=np.float32)[:, None]
	xs = np.linspace(0, 1, W, dtype=np.float32)[None, :]
	top = np.array(hexc("#070b0d"), np.float32)
	mid = np.array(hexc("#26322f"), np.float32)
	low = np.array(hexc("#2b2722"), np.float32)
	bot = np.array(hexc("#0b0a09"), np.float32)
	hz = 0.645
	g = np.clip(ys / hz, 0, 1) ** 2.2
	sky = top * (1 - g[..., None]) + mid * g[..., None]
	gl = np.clip((ys - hz) / (1 - hz), 0, 1) ** 0.8
	ground = low * (1 - gl[..., None]) + bot * gl[..., None]
	img = np.where((ys < hz)[..., None], sky, ground)
	img = np.broadcast_to(img, (H, W, 3)).copy()

	fogc = np.array(hexc("#6d7d77"), np.float32)
	n1 = noise(W, H, 900 * SC, 5, 1)
	n2 = noise(W, H, 220 * SC, 4, 2)
	fog = np.clip((n1 * 0.7 + n2 * 0.3 - 0.33) * 2.0, 0, 1)

	# brilho volumétrico atrás do choque (a luz atravessa a névoa e o portal)
	cx, cy = CLASH[0] / 3840, CLASH[1] / 2160
	d = np.sqrt(((xs - cx) * 1.7) ** 2 + (ys - cy - 0.12) ** 2)
	halo = np.exp(-(d / 0.30) ** 2) * (0.55 + 0.45 * fog)
	halo_c = np.array(hexc("#c9d6cf"), np.float32)
	img += halo[..., None] * halo_c * 0.42

	def layer(draw, color, haze):
		s, c = surf()
		draw(c)
		s.flush()
		_, a = to_np(s)
		col = np.array(hexc(color), np.float32)
		f = np.clip(haze + 0.25 * fog, 0, 1)[..., None]
		lit = col * (1 - f) + (fogc * 0.55 + halo[..., None] * halo_c * 0.5) * f
		return a, lit

	def monolith(c, x, base, w, h, cap=40):
		poly(c, [(x - w / 2, base), (x - w * 0.43, base - h), (x - w * 0.53, base - h - cap * 0.4), (x - w * 0.5, base - h - cap),
				 (x + w * 0.5, base - h - cap), (x + w * 0.53, base - h - cap * 0.4), (x + w * 0.43, base - h), (x + w / 2, base)])
		c.fill()

	# plano distante: muralhas e torres em névoa
	def far(c):
		c.set_source_rgba(1, 1, 1, 1)
		poly(c, [(0, 1395), (0, 980), (260, 950), (420, 1000), (640, 900), (900, 930), (1100, 1010), (1400, 1000), (1400, 1395)])
		c.fill()
		poly(c, [(2900, 1395), (2950, 1000), (3200, 960), (3420, 860), (3600, 900), (3840, 870), (3840, 1395)])
		c.fill()
		for (x, base, w, h) in ((560, 1395, 120, 760), (3330, 1395, 130, 820), (820, 1395, 80, 560)):
			monolith(c, x, base, w, h, 30)

	# portal do templo atrás do choque: moldura inclinada, interior aceso
	GX, GB, GW, GH = 2170, 1395, 1560, 1130

	def gate(c):
		c.set_source_rgba(1, 1, 1, 1)
		w, h, cx, base = GW, GH, GX, GB
		poly(c, [(cx - w / 2, base), (cx - w * 0.37, base - h), (cx + w * 0.37, base - h), (cx + w / 2, base),
				 (cx + w * 0.29, base), (cx + w * 0.21, base - h * 0.78), (cx - w * 0.21, base - h * 0.78), (cx - w * 0.29, base)])
		c.fill()
		poly(c, [(cx - w * 0.48, base - h + 6), (cx + w * 0.48, base - h + 6), (cx + w * 0.44, base - h - h * 0.07), (cx - w * 0.44, base - h - h * 0.07)])
		c.fill()
		# relevos no batente
		for k in range(5):
			y = base - h * (0.12 + 0.15 * k)
			for s_ in (-1, 1):
				poly(c, [(cx + s_ * w * 0.30, y), (cx + s_ * w * (0.40 - 0.02 * k), y), (cx + s_ * w * (0.40 - 0.02 * k), y - 14), (cx + s_ * w * 0.30, y - 14)])
				c.fill()

	def mid_(c):
		c.set_source_rgba(1, 1, 1, 1)
		for (x, base, w, h) in ((330, 1410, 230, 1420), (3500, 1410, 250, 1500), (1180, 1400, 120, 880), (3080, 1400, 130, 940)):
			monolith(c, x, base, w, h, 46)
		# estátua de um antigo guardião encapuzado, mãos no pomo de uma espada fincada
		poly(c, [(690, 1400), (705, 1262), (1165, 1262), (1180, 1400)])
		c.fill()
		poly(c, [(668, 1266), (1192, 1266), (1180, 1232), (680, 1232)])
		c.fill()
		catmull(c, [(772, 1236), (792, 990), (810, 820), (858, 705), (930, 676), (1002, 700), (1048, 812), (1066, 990), (1088, 1236)], tension=0.4)
		c.fill()
		catmull(c, [(872, 650), (878, 566), (928, 520), (984, 548), (996, 628), (978, 690), (900, 694)], tension=0.45)
		c.fill()
		poly(c, [(919, 880), (941, 880), (941, 1236), (930, 1260), (919, 1236)])
		c.fill()
		poly(c, [(866, 866), (994, 866), (990, 888), (870, 888)])
		c.fill()
		# ombro quebrado
		c.set_operator(cairo.OPERATOR_CLEAR)
		poly(c, [(1002, 690), (1070, 760), (1080, 700), (1030, 660)])
		c.fill()
		c.set_operator(cairo.OPERATOR_OVER)

	def near(c):
		c.set_source_rgba(1, 1, 1, 1)
		monolith(c, 40, 2200, 380, 2400, 60)
		monolith(c, 3830, 2200, 420, 2400, 60)

	for draw, col, haze in ((far, "#3e4a47", 0.78), (gate, "#1a2120", 0.42), (mid_, "#141a19", 0.30), (near, "#07090a", 0.05)):
		a, lit = layer(draw, col, haze)
		img = img * (1 - a[..., None]) + lit * a[..., None]

	# interior do portal: luz atravessando
	s, c = surf()
	w, h = GW, GH
	poly(c, [(GX - w * 0.29, GB), (GX - w * 0.21, GB - h * 0.78), (GX + w * 0.21, GB - h * 0.78), (GX + w * 0.29, GB)])
	c.set_source_rgba(1, 1, 1, 1)
	c.fill()
	s.flush()
	_, ga = to_np(s)
	img += (soft_blur(ga[..., None] * np.ones(3, np.float32), 14) * np.array(hexc("#8fa39a"), np.float32) * 0.18)

	# névoa baixa na frente da arquitetura, rente ao chão
	band = np.exp(-((ys - 0.66) / 0.07) ** 2)
	fm = (fog * band * 0.5)[..., None]
	img = img * (1 - fm) + fogc * 0.7 * fm

	# chão: lajes em perspectiva, textura de pedra e poeira
	s, c = surf()
	c.set_line_width(2.5 * SC)
	vpx = 2170
	for i in range(-14, 15):
		x = 2170 + i * 430
		c.move_to(*P(vpx + (x - vpx) * 0.16, 1395))
		c.line_to(*P(x, 2160))
	for k in range(1, 9):
		y = 1395 + (2160 - 1395) * (k / 9) ** 1.7
		c.move_to(*P(0, y))
		c.line_to(*P(3840, y))
	c.set_source_rgba(0, 0, 0, 1)
	c.stroke()
	s.flush()
	_, la = to_np(s)
	gmask = np.clip((ys - 0.645) * 60, 0, 1)
	img = img * (1 - (la * gmask * 0.18)[..., None])
	tex = noise(W, H, 50 * SC, 4, 5)
	img = img * (1 + (tex[..., None] - 0.5) * 0.35 * gmask[..., None])
	# pinceladas: ruído borrado numa direção, como tinta arrastada
	br = np.random.default_rng(9).random((H // 2, W // 2)).astype(np.float32)
	L = int(60 * SC) | 1
	k = np.zeros((L, L), np.float32)
	cv2.line(k, (0, int(L * 0.65)), (L - 1, int(L * 0.35)), 1.0, 1)
	k /= k.sum()
	br = cv2.filter2D(br, -1, k)
	br = cv2.resize(br, (W, H), interpolation=cv2.INTER_LINEAR)
	br = (br - br.mean()) / (br.std() + 1e-5)
	img = img * (1 + br[..., None] * 0.014)
	return img, fog


# ---------------------------------------------------------------- personagens

SKIN = "#c89a7c"
SKIN_D = "#8f6350"
VEST = "#4a4540"
VEST_D = "#2e2a27"
CLOTH_BLK = "#1c1b1d"
GLOVE = "#232120"
BELT = "#141313"
HAIR = "#0d0c0e"
SITH_ROBE = "#151214"
SITH_RED = "#3a1013"


class Figure:
	"""figura feita de partes; cada parte guarda a máscara para a luz de recorte"""

	def __init__(self, name, dx=0):
		self.name = name
		self.dx = dx
		self.parts = []	# (nome, função de desenho, cor, brilho)

	def part(self, name, draw, color, gloss=0.25, detail=None):
		self.parts.append((name, draw, color, gloss, detail))

	def render(self, light_col, ldx, ldy, ambient):
		"""silhueta escura; o recorte de luz vem do contorno da figura inteira e, mais fraco,
		das partes que ficam na frente do corpo (braços, mãos, cabeça)"""
		FRONT = {"braco_frente": 0.55, "antebraco_frente": 0.5, "maos": 0.6, "cabeca": 0.9, "cabelo": 0.2,
				 "aba_frente": 0.35, "coxa_frente": 0.3, "manga": 0.45, "capuz": 0.7, "cabo": 1.0, "gola": 0.3,
				 "bota_frente": 0.35, "canela_frente": 0.3}
		albedo = np.zeros((H, W, 3), np.float32)
		alpha = np.zeros((H, W), np.float32)
		inner = np.zeros((H, W), np.float32)

		def rimmap(a, soft, width):
			m = blur(a, soft)
			gx = cv2.Sobel(m, cv2.CV_32F, 1, 0, ksize=3)
			gy = cv2.Sobel(m, cv2.CV_32F, 0, 1, ksize=3)
			gl = np.sqrt(gx * gx + gy * gy) + 1e-5
			facing = np.clip((-gx / gl) * ldx + (-gy / gl) * ldy, 0, 1)
			dist = cv2.distanceTransform((a > 0.5).astype(np.uint8), cv2.DIST_L2, 3) / SC
			return facing ** 2.2 * np.exp(-dist / width), np.exp(-dist / 55.0) * facing

		for name, draw, color, gloss, detail in self.parts:
			s, c = surf()
			c.translate(self.dx * SC, 0)
			draw(c)
			c.set_source_rgba(*hexc(color), 1)
			c.fill()
			if detail:
				detail(c)
			s.flush()
			rgb, a = to_np(s)
			k = FRONT.get(name, 0.0)
			if k > 0:
				r, _ = rimmap(a, 5, 4.0)
				inner = inner * (1 - a) + r * k * (0.6 + gloss) * a
			else:
				inner = inner * (1 - a)
			albedo = albedo * (1 - a[..., None]) + rgb * a[..., None]
			alpha = np.maximum(alpha, a)
		outer, vol = rimmap(alpha, 6, 6.5)
		rim = np.maximum(outer * 1.25, inner)
		shade = 0.12 + 0.42 * vol
		col = albedo * (ambient + light_col * shade[..., None]) + light_col * rim[..., None] * 2.2
		return np.clip(col, 0, 1.6), alpha


def siegfried():
	f = Figure("siegfried")
	# perna de trás (esquerda, estendida para trás, calcanhar no ar)
	f.part("coxa_tras", lambda c: catmull(c, limb((1395, 1185), (1195, 1535), 84, 58, 0.14, 1)), CLOTH_BLK, 0.2)
	f.part("canela_tras", lambda c: catmull(c, limb((1195, 1535), (1010, 1868), 57, 38, 0.22, -1)), CLOTH_BLK, 0.2)
	f.part("bota_tras", lambda c: catmull(c, [(1060, 1720), (1005, 1800), (968, 1880), (905, 1946), (888, 1968), (950, 1974),
											(1012, 1930), (1060, 1860), (1085, 1760)], tension=0.4), "#121011", 0.35)
	# perna da frente (dobrada)
	f.part("coxa_frente", lambda c: catmull(c, limb((1478, 1180), (1678, 1455), 90, 62, 0.16, -1)), "#1d1b1d", 0.25)
	f.part("canela_frente", lambda c: catmull(c, limb((1678, 1455), (1716, 1868), 60, 40, 0.24, 1)), "#1d1b1d", 0.25)
	f.part("bota_frente", lambda c: catmull(c, [(1665, 1640), (1760, 1640), (1768, 1820), (1790, 1895), (1880, 1932), (1902, 1968),
											 (1690, 1972), (1668, 1890), (1660, 1760)], tension=0.4), "#121011", 0.4)
	# túnica até os joelhos, aberta dos lados e esvoaçando para trás
	f.part("aba_tras", lambda c: catmull(c, [(1362, 1100), (1318, 1230), (1250, 1360), (1175, 1470), (1120, 1520), (1185, 1540),
										  (1255, 1505), (1330, 1460), (1395, 1380), (1432, 1240)]), VEST_D, 0.15,
		   detail=lambda c: folds(c, [[(1365, 1150), (1270, 1400), (1170, 1510)], [(1405, 1200), (1340, 1420)]]))
	f.part("aba_frente", lambda c: catmull(c, [(1440, 1120), (1545, 1125), (1620, 1260), (1675, 1395), (1640, 1440), (1560, 1435),
											(1480, 1390), (1420, 1260)]), VEST, 0.3,
		   detail=lambda c: folds(c, [[(1500, 1160), (1580, 1300), (1620, 1420)]]))
	# braço de trás (direito)
	f.part("braco_tras", lambda c: catmull(c, limb((1532, 748), (1648, 852), 50, 40, 0.3, -1)), SKIN_D, 0.35)
	f.part("antebraco_tras", lambda c: catmull(c, limb((1648, 852), (1762, 868), 42, 32, 0.15, 1)), GLOVE, 0.35)
	# tronco: colete sem mangas, inclinado para frente
	f.part("tronco", lambda c: catmull(c, [(1400, 690), (1355, 765), (1335, 880), (1342, 1000), (1360, 1085), (1530, 1080),
										   (1560, 990), (1592, 880), (1588, 790), (1548, 715), (1478, 688)]), VEST, 0.35,
		   detail=lambda c: vest_detail(c))
	f.part("cinto", lambda c: catmull(c, [(1352, 1048), (1548, 1040), (1560, 1100), (1548, 1158), (1360, 1166), (1345, 1105)]), BELT, 0.5,
		   detail=lambda c: belt_detail(c))
	f.part("capuz", lambda c: catmull(c, [(1372, 690), (1430, 650), (1478, 668), (1500, 720), (1462, 770), (1398, 776), (1356, 742)]), "#1c1a1a", 0.25,
		   detail=lambda c: folds(c, [[(1390, 700), (1430, 740), (1470, 750)]]))
	f.part("gola", lambda c: catmull(c, [(1448, 540), (1505, 528), (1545, 548), (1556, 630), (1578, 712), (1500, 732), (1404, 714), (1428, 630)], tension=0.4), CLOTH_BLK, 0.35,
		   detail=lambda c: folds(c, [[(1450, 640), (1500, 650), (1548, 640)], [(1440, 680), (1500, 695), (1560, 685)]]))
	# braço da frente (esquerdo): pele no braço, luva longa até o cotovelo
	f.part("braco_frente", lambda c: catmull(c, limb((1452, 772), (1560, 942), 64, 47, 0.38, 1)), SKIN, 0.6,
		   detail=lambda c: arm_detail(c))
	f.part("antebraco_frente", lambda c: catmull(c, limb((1560, 942), (1688, 922), 50, 37, 0.2, -1)), GLOVE, 0.45,
		   detail=lambda c: glove_detail(c))
	f.part("maos", lambda c: catmull(c, [(1662, 900), (1715, 878), (1770, 846), (1802, 862), (1798, 898), (1745, 936), (1700, 962), (1660, 952)]), GLOVE, 0.5)
	f.part("cabo", lambda c: saber_hilt(c, BLUE_HILT), "#9aa3a8", 0.9)
	# cabeça de perfil olhando para o choque
	f.part("cabeca", lambda c: head_profile(c), SKIN, 0.7, detail=lambda c: face_detail(c))
	f.part("cabelo", lambda c: hair(c), HAIR, 0.45, detail=lambda c: hair_detail(c))
	return f


def folds(c, lines):
	c.save()
	c.set_line_width(6 * SC)
	c.set_line_cap(cairo.LINE_CAP_ROUND)
	for pts in lines:
		c.set_source_rgba(0, 0, 0, 0.35)
		catmull(c, pts, closed=False)
		c.stroke()
	c.restore()


def glove_detail(c):
	c.save()
	# punho da luva (borda dobrada no cotovelo) e costuras
	c.set_source_rgba(0.02, 0.02, 0.02, 0.9)
	catmull(c, limb((1548, 944), (1582, 940), 56, 52, 0.0))
	c.fill()
	c.set_line_width(2 * SC)
	c.set_source_rgba(1, 1, 1, 0.08)
	catmull(c, [(1600, 925), (1640, 915), (1680, 905)], closed=False)
	c.stroke()
	c.restore()


# cabeça: coordenadas locais (unidade = altura da cabeça), virada para a direita, centro do crânio
HEAD_C = (1494, 462)
HEAD_H = 222
HEAD_TILT = -0.15


def hp(x, y):
	ca, sa = math.cos(HEAD_TILT), math.sin(HEAD_TILT)
	return (HEAD_C[0] + (x * ca - y * sa) * HEAD_H, HEAD_C[1] + (x * sa + y * ca) * HEAD_H)


def head_profile(c):
	pts = [(-0.02, -0.52), (0.20, -0.47), (0.33, -0.32), (0.385, -0.14), (0.40, -0.07), (0.375, 0.0), (0.44, 0.10),
		   (0.475, 0.16), (0.43, 0.19), (0.415, 0.215), (0.43, 0.25), (0.405, 0.275), (0.415, 0.30), (0.395, 0.33),
		   (0.36, 0.36), (0.375, 0.42), (0.33, 0.47), (0.16, 0.48), (0.02, 0.40), (-0.06, 0.30), (-0.18, 0.18),
		   (-0.33, 0.05), (-0.37, -0.15), (-0.30, -0.38)]
	catmull(c, [hp(*p) for p in pts], tension=0.42)


def face_detail(c):
	c.save()
	# sombra da órbita e da maçã do rosto
	c.set_source_rgba(*hexc(SKIN_D), 0.55)
	catmull(c, [hp(*p) for p in [(0.18, -0.14), (0.36, -0.12), (0.35, -0.01), (0.22, 0.02)]])
	c.fill()
	c.set_source_rgba(*hexc(SKIN_D), 0.35)
	catmull(c, [hp(*p) for p in [(0.05, 0.06), (0.25, 0.12), (0.30, 0.32), (0.10, 0.40), (-0.02, 0.25)]])
	c.fill()
	# olho amarelo
	c.set_source_rgba(0.05, 0.04, 0.04, 1)
	catmull(c, [hp(*p) for p in [(0.25, -0.065), (0.335, -0.075), (0.35, -0.045), (0.27, -0.035)]])
	c.fill()
	c.set_source_rgba(*hexc("#f2c23a"), 1)
	cx, cy = hp(0.318, -0.058)
	c.arc(*P(cx, cy), 6.2 * SC, 0, 2 * math.pi)
	c.fill()
	c.set_source_rgba(1, 0.95, 0.7, 0.9)
	c.arc(*P(cx + 3, cy - 2), 1.8 * SC, 0, 2 * math.pi)
	c.fill()
	# sobrancelha
	c.set_source_rgba(0.06, 0.05, 0.06, 0.95)
	c.set_line_width(7 * SC)
	c.set_line_cap(cairo.LINE_CAP_ROUND)
	catmull(c, [hp(*p) for p in [(0.20, -0.13), (0.30, -0.145), (0.375, -0.125)]], closed=False)
	c.stroke()
	# cicatriz na bochecha esquerda
	c.set_source_rgba(*hexc("#9b3b31"), 0.95)
	c.set_line_width(8 * SC)
	catmull(c, [hp(*p) for p in [(0.13, 0.03), (0.19, 0.11), (0.24, 0.20)]], closed=False)
	c.stroke()
	c.set_source_rgba(*hexc("#e4a08a"), 0.6)
	c.set_line_width(2.5 * SC)
	catmull(c, [hp(*p) for p in [(0.14, 0.02), (0.20, 0.10), (0.25, 0.19)]], closed=False)
	c.stroke()
	# orelha
	c.set_source_rgba(*hexc(SKIN_D), 0.9)
	catmull(c, [hp(*p) for p in [(-0.07, -0.03), (-0.02, -0.04), (-0.005, 0.07), (-0.035, 0.13), (-0.08, 0.08)]])
	c.fill()
	# lábios e queixo
	c.set_source_rgba(0.35, 0.18, 0.15, 0.7)
	c.set_line_width(3 * SC)
	catmull(c, [hp(*p) for p in [(0.33, 0.27), (0.40, 0.275)]], closed=False)
	c.stroke()
	# barba por fazer no maxilar
	c.set_source_rgba(0.12, 0.10, 0.10, 0.22)
	catmull(c, [hp(*p) for p in [(0.02, 0.32), (0.20, 0.38), (0.36, 0.38), (0.33, 0.46), (0.16, 0.48), (0.02, 0.40)]])
	c.fill()
	c.restore()


def hair(c):
	# topo longo penteado para trás, laterais raspadas (undercut)
	pts = [(0.24, -0.38), (0.30, -0.47), (0.25, -0.60), (0.10, -0.68), (-0.10, -0.70), (-0.32, -0.62), (-0.52, -0.52),
		   (-0.64, -0.42), (-0.52, -0.38), (-0.40, -0.30), (-0.30, -0.33), (-0.10, -0.40), (0.10, -0.40)]
	catmull(c, [hp(*p) for p in pts], tension=0.45)


def hair_detail(c):
	c.save()
	# lateral raspada
	c.set_source_rgba(0.16, 0.13, 0.13, 0.75)
	catmull(c, [hp(*p) for p in [(-0.30, -0.33), (-0.06, -0.38), (0.0, -0.28), (-0.10, -0.12), (-0.24, -0.02), (-0.35, -0.12)]])
	c.fill()
	# mechas
	c.set_line_width(3 * SC)
	for k in range(9):
		t = k / 8
		a = (0.22 - 0.05 * t, -0.42 - 0.2 * t)
		b = (-0.55 + 0.1 * t, -0.44 - 0.05 * t)
		m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2 - 0.12)
		c.set_source_rgba(0.30, 0.33, 0.38, 0.28)
		catmull(c, [hp(*a), hp(*m), hp(*b)], closed=False)
		c.stroke()
	c.restore()


def vest_detail(c):
	c.save()
	# lapela cruzada (gola em V) e textura de tecido grosso
	c.set_source_rgba(*hexc(VEST_D), 0.9)
	catmull(c, [(1470, 730), (1565, 735), (1540, 880), (1490, 1040), (1455, 1040), (1468, 880)])
	c.fill()
	c.set_source_rgba(*hexc(CLOTH_BLK), 0.9)
	catmull(c, [(1495, 735), (1550, 740), (1522, 860), (1488, 950)])
	c.fill()
	c.set_line_width(2 * SC)
	r = np.random.default_rng(3)
	for _ in range(70):
		x = 1345 + r.random() * 230
		y = 720 + r.random() * 340
		c.set_source_rgba(0, 0, 0, 0.12)
		c.move_to(*P(x, y))
		c.line_to(*P(x + r.normal(0, 6), y + 30 + r.random() * 40))
		c.stroke()
	c.restore()


def belt_detail(c):
	c.save()
	c.set_source_rgba(0.04, 0.04, 0.04, 1)
	poly(c, [(1325, 1070), (1550, 1062), (1550, 1072), (1325, 1080)])
	c.fill()
	# emblema dourado simples na fivela (losango com asas estilizadas)
	cx, cy = 1528, 1100
	c.set_source_rgba(*hexc("#141212"), 1)
	poly(c, [(cx - 30, cy), (cx - 15, cy - 26), (cx + 15, cy - 26), (cx + 30, cy), (cx + 15, cy + 26), (cx - 15, cy + 26)])
	c.fill()
	c.set_source_rgba(*hexc("#c8a96a"), 1)
	poly(c, [(cx, cy - 19), (cx + 5, cy), (cx, cy + 19), (cx - 5, cy)])
	c.fill()
	c.set_line_width(3 * SC)
	for s in (-1, 1):
		catmull(c, [(cx + s * 7, cy + 12), (cx + s * 16, cy - 4), (cx + s * 12, cy - 16)], closed=False)
		c.stroke()
	c.restore()


def arm_detail(c):
	c.save()
	# deltoide e bíceps marcados
	c.set_source_rgba(*hexc(SKIN_D), 0.45)
	catmull(c, [(1462, 830), (1515, 872), (1552, 930), (1525, 938), (1480, 885)])
	c.fill()
	# veia/tendão do antebraço sob a luz: um traço claro no bíceps
	c.set_source_rgba(1, 0.85, 0.75, 0.18)
	catmull(c, [(1470, 790), (1520, 820), (1560, 880), (1535, 870), (1488, 815)])
	c.fill()
	c.restore()


def saber_hilt(c, hilt):
	(ax, ay), (bx, by) = hilt
	pts = limb((ax - (bx - ax) * 0.1, ay - (by - ay) * 0.1), (bx, by), 13, 15, 0.0)
	catmull(c, pts, tension=0.1)


def sith():
	f = Figure("sith", SITH_DX)
	# capa enorme esvoaçando para trás (direita)
	f.part("capa", lambda c: catmull(c, [(2700, 650), (2800, 660), (2950, 720), (3150, 800), (3420, 860), (3640, 930),
										(3540, 1010), (3420, 1120), (3330, 1360), (3220, 1640), (3150, 1870), (2990, 1840),
										(2870, 1760), (2780, 1480), (2730, 1100), (2680, 820)]), SITH_ROBE, 0.3,
		   detail=lambda c: cape_detail(c))
	f.part("coxa_tras", lambda c: catmull(c, limb((2760, 1200), (2890, 1530), 80, 56, 0.1)), "#120f11", 0.2)
	f.part("canela_tras", lambda c: catmull(c, limb((2890, 1530), (3030, 1840), 54, 38, 0.15)), "#120f11", 0.2)
	f.part("bota_tras", lambda c: catmull(c, [(2995, 1740), (3070, 1760), (3110, 1860), (3160, 1896), (2980, 1902), (2978, 1800)], tension=0.4), "#0b0a0b", 0.35)
	f.part("coxa_frente", lambda c: catmull(c, limb((2680, 1190), (2560, 1480), 84, 58, 0.12, 1)), "#141113", 0.2)
	f.part("canela_frente", lambda c: catmull(c, limb((2560, 1480), (2500, 1830), 56, 40, 0.15)), "#141113", 0.2)
	f.part("bota_frente", lambda c: catmull(c, [(2545, 1700), (2535, 1800), (2475, 1850), (2365, 1880), (2360, 1902), (2555, 1902), (2565, 1800)], tension=0.4), "#0b0a0b", 0.35)
	# saia rasgada do robe
	f.part("saia", lambda c: catmull(c, [(2650, 1080), (2840, 1075), (2930, 1280), (2970, 1480), (2885, 1430), (2820, 1520),
										 (2740, 1440), (2650, 1520), (2590, 1420), (2605, 1240)]), "#1a1416", 0.25,
		   detail=lambda c: folds(c, [[(2700, 1110), (2690, 1350), (2660, 1500)], [(2800, 1110), (2840, 1320), (2820, 1500)]]))
	# braço de trás
	f.part("braco_tras", lambda c: catmull(c, limb((2690, 705), (2570, 505), 50, 40, 0.2)), "#171214", 0.3)
	f.part("antebraco_tras", lambda c: catmull(c, limb((2570, 505), (2425, 330), 40, 30, 0.15)), "#100d0e", 0.3)
	# tronco inclinado para frente no golpe
	f.part("tronco", lambda c: catmull(c, [(2600, 705), (2690, 660), (2790, 690), (2845, 830), (2845, 990), (2835, 1110),
										   (2640, 1120), (2600, 990), (2585, 840)]), "#1d171a", 0.3,
		   detail=lambda c: sith_detail(c))
	f.part("faixa", lambda c: catmull(c, [(2598, 1010), (2840, 1000), (2846, 1070), (2610, 1082)]), SITH_RED, 0.4)
	# capuz em perfil, bico para frente
	f.part("capuz", lambda c: catmull(c, [(2606, 520), (2618, 478), (2652, 440), (2722, 418), (2795, 455), (2826, 560), (2838, 680), (2762, 722),
										  (2680, 705), (2636, 648), (2612, 585)], tension=0.42), "#1a1517", 0.4,
		   detail=lambda c: hood_detail(c))
	# braço da frente com manga larga pendendo
	f.part("braco_frente", lambda c: catmull(c, limb((2610, 745), (2525, 525), 58, 46, 0.25, -1)), "#1d171a", 0.35)
	f.part("manga", lambda c: catmull(c, [(2530, 545), (2482, 462), (2425, 402), (2398, 444), (2430, 565), (2495, 680), (2555, 742),
										  (2598, 700)], tension=0.4), "#201a1d", 0.35,
		   detail=lambda c: folds(c, [[(2470, 470), (2480, 600), (2540, 710)]]))
	f.part("antebraco_frente", lambda c: catmull(c, limb((2525, 525), (2400, 345), 40, 31, 0.12)), "#120e10", 0.35)
	f.part("maos", lambda c: catmull(c, [(2330, 330), (2378, 288), (2440, 282), (2452, 325), (2402, 365), (2340, 372)]), "#0e0b0c", 0.45)
	f.part("cabo", lambda c: saber_hilt(c, RED_HILT), "#6d6a6c", 0.9)
	return f


def cape_detail(c):
	c.save()
	c.set_line_width(5 * SC)
	for pts in ([(2790, 700), (2940, 900), (3040, 1300), (3040, 1820)], [(2900, 740), (3140, 950), (3240, 1350)],
				[(3100, 820), (3340, 980), (3420, 1080)], [(2750, 900), (2820, 1300), (2880, 1740)]):
		c.set_source_rgba(0, 0, 0, 0.45)
		catmull(c, pts, closed=False)
		c.stroke()
	# borda interna vermelha da capa
	c.set_source_rgba(*hexc(SITH_RED), 0.9)
	catmull(c, [(3640, 930), (3540, 1010), (3420, 1120), (3330, 1360), (3220, 1640), (3150, 1870), (3180, 1870), (3250, 1640),
				(3360, 1370), (3450, 1130), (3560, 1030)])
	c.fill()
	c.restore()


def sith_detail(c):
	c.save()
	c.set_source_rgba(*hexc(SITH_RED), 0.55)
	catmull(c, [(2585, 690), (2650, 670), (2630, 880), (2610, 1000), (2585, 1000), (2595, 860)])
	c.fill()
	c.restore()


def hood_detail(c):
	c.save()
	# abertura do capuz: rosto na sombra, olhos acesos
	c.set_source_rgba(0.015, 0.008, 0.01, 1)
	catmull(c, [(2625, 520), (2660, 478), (2710, 492), (2725, 580), (2691, 650), (2643, 630), (2623, 575)])
	c.fill()
	for (x, y, k) in ((2642, 552, 1.0), (2671, 556, 0.6)):
		c.set_source_rgba(1.0, 0.55, 0.18, k)
		poly(c, [(x - 9, y), (x + 3, y - 4), (x + 9, y + 1), (x - 3, y + 4)])
		c.fill()
	c.set_line_width(5 * SC)
	c.set_source_rgba(0, 0, 0, 0.45)
	catmull(c, [(2720, 460), (2775, 540), (2785, 650)], closed=False)
	c.stroke()
	c.restore()


# ---------------------------------------------------------------- lâminas, brilho e partículas

def blades_layer():
	"""lâmina = núcleo branco + borda saturada + halo colorido em camadas"""
	edge, ec = surf()
	white, wc = surf()
	glow, gc = surf()
	for (a, b, col, w) in ((BLUE_HILT[1], BLUE_TIP, (0.12, 0.52, 1.0), 24), (RED_HILT[1], RED_TIP, (1.0, 0.06, 0.10), 24)):
		for cc in (ec, wc, gc):
			cc.set_line_cap(cairo.LINE_CAP_ROUND)
		gc.set_source_rgba(*col, 1)
		gc.set_line_width(w * 2.6 * SC)
		gc.move_to(*P(*a)); gc.line_to(*P(*b)); gc.stroke()
		ec.set_source_rgba(*[0.35 + 0.65 * x for x in col], 1)
		ec.set_line_width(w * 1.25 * SC)
		ec.move_to(*P(*a)); ec.line_to(*P(*b)); ec.stroke()
		wc.set_source_rgba(1, 1, 1, 1)
		wc.set_line_width(w * 0.62 * SC)
		wc.move_to(*P(*a)); wc.line_to(*P(*b)); wc.stroke()
	for x in (edge, white, glow):
		x.flush()
	e, ea = to_np(edge)
	_, wa = to_np(white)
	g, ga = to_np(glow)
	g = g * ga[..., None]
	gl = blur(g, 5) * 0.9 + soft_blur(g, 22) * 0.75 + soft_blur(g, 80) * 0.5 + soft_blur(g, 260) * 0.32
	edge_rgb = e * ea[..., None]
	return (blur(edge_rgb, 2.0), blur(ea, 2.0), blur(wa, 1.2)), gl


def clash_flare():
	img = np.zeros((H, W, 3), np.float32)
	cx, cy = P(*CLASH)
	ys, xs = np.mgrid[0:H, 0:W].astype(np.float32)
	d = np.sqrt((xs - cx) ** 2 + (ys - cy) ** 2) / SC
	core = np.exp(-(d / 18) ** 2) * 2.5 + np.exp(-(d / 70) ** 2) * 0.6 + np.exp(-(d / 320) ** 2) * 0.16
	img += core[..., None] * CLASHC
	# raios anamórficos
	ang = np.arctan2(ys - cy, xs - cx)
	streak = np.exp(-((ys - cy) / (3 * SC)) ** 2) * np.exp(-np.abs(xs - cx) / (420 * SC)) * 0.35
	img += streak[..., None] * np.array([0.8, 0.9, 1.0], np.float32)
	rays = (0.5 + 0.5 * np.cos(ang * 6 + 0.4)) ** 16 * np.exp(-d / 200) * 0.45
	img += rays[..., None] * CLASHC
	return img


def sparks():
	s, c = surf()
	r = np.random.default_rng(11)
	c.set_line_cap(cairo.LINE_CAP_ROUND)
	for _ in range(95):
		ang = r.normal(-0.6, 1.3)
		sp = r.random() ** 1.6 * 900 + 40
		x0 = CLASH[0] + math.cos(ang) * r.random() * 30
		y0 = CLASH[1] + math.sin(ang) * r.random() * 30
		# trajetória com gravidade
		pts = []
		for k in range(6):
			t = k / 5 * 0.45
			pts.append((x0 + math.cos(ang) * sp * t, y0 + math.sin(ang) * sp * t + 900 * t * t))
		hot = r.random()
		col = (1.0, 0.85 - 0.4 * hot, 0.55 - 0.45 * hot) if r.random() < 0.6 else (0.75, 0.92, 1.0)
		c.set_source_rgba(*col, 0.9)
		c.set_line_width((1.5 + r.random() * 3.5) * SC)
		a, b = pts[-3], pts[-1]
		c.move_to(*P(*a))
		c.line_to(*P(*b))
		c.stroke()
	s.flush()
	img, a = to_np(s)
	img = img * a[..., None]
	return img + soft_blur(img, 14) * 1.5


def embers(front):
	"""brasas e cinzas no ar; as da frente ficam grandes e desfocadas (bokeh), como as pétalas de Absolver"""
	s, c = surf()
	r = np.random.default_rng(21 if front else 22)
	n = 12 if front else 240
	for _ in range(n):
		x = r.random() * 3840
		y = r.random() * 2160
		if front:
			while 520 < x < 3300 and y < 1880:
				x = r.random() * 3840
				y = r.random() * 2160
			rad = 14 + r.random() * 40
			warm = r.random() < 0.75
		else:
			rad = 1.5 + r.random() ** 3 * 7
			warm = r.random() < (0.25 + 0.55 * (x / 3840))
		col = (1.0, 0.45 + r.random() * 0.3, 0.2) if warm else (0.55, 0.85, 1.0)
		if not front and r.random() < 0.35:
			col = (0.7, 0.72, 0.7)
		c.set_source_rgba(*col, (0.35 + r.random() * 0.4) if front else (0.5 + r.random() * 0.5))
		c.arc(*P(x, y), rad * SC, 0, 2 * math.pi)
		c.fill()
	s.flush()
	img, a = to_np(s)
	img = img * a[..., None]
	if front:
		return soft_blur(img, 22) * 1.2
	return blur(img, 1.2) + soft_blur(img, 10) * 1.2


def facets(col, alpha, density, strength, seed):
	"""facetas de baixo polígono (o acabamento de Absolver): cada triângulo varia levemente o brilho"""
	r = np.random.default_rng(seed)
	ys, xs = np.nonzero(alpha > 0.5)
	if len(xs) == 0:
		return col
	n = int(len(xs) * density)
	idx = r.choice(len(xs), size=min(n, len(xs)), replace=False)
	pts = np.stack([xs[idx], ys[idx]], 1).astype(np.float32)
	tri = Delaunay(pts)
	mod = np.ones((H, W), np.float32)
	for t in tri.simplices:
		p = pts[t].astype(np.int32)
		cv2.fillConvexPoly(mod, p, float(1 + r.normal(0, strength)), lineType=cv2.LINE_AA)
	return col * mod[..., None]


def grade(img):
	# viragem de cor: sombras frias, médios esverdeados, altas quentes; vinheta; grão
	lum = img.mean(-1, keepdims=True)
	shadows = np.array(hexc("#0f1c22"), np.float32)
	img = img + shadows * (1 - np.clip(lum * 2, 0, 1)) * 0.35
	ys = np.linspace(-1, 1, H, dtype=np.float32)[:, None]
	xs = np.linspace(-1, 1, W, dtype=np.float32)[None, :]
	vig = 1 - 0.38 * np.clip((xs * xs * 0.8 + ys * ys) - 0.15, 0, 1)
	img = img * vig[..., None]
	# tone map suave
	k = 0.72
	img = np.where(img < k, img, k + (1 - k) * (1 - np.exp(-(img - k) / (1 - k))))
	grain = np.random.default_rng(5).normal(0, 0.012, (H, W, 1)).astype(np.float32)
	return np.clip(img + grain, 0, 1)


def main():
	os.makedirs(OUTDIR, exist_ok=True)
	os.makedirs(PK3, exist_ok=True)
	img, fog = background()
	lcol, ldx, ldy = lights()
	# luz das lâminas no cenário (chão e névoa)
	ground_light = soft_blur(lcol, 40)
	ysg = np.linspace(0, 1, H, dtype=np.float32)[:, None, None]
	gmask = np.clip((ysg - 0.645) * 40, 0, 1)
	img = img + ground_light * img * (0.6 + 2.2 * gmask) + ground_light * 0.04

	# sombras de contato sob os pés e reflexo das lâminas no piso polido
	s_, c_ = surf()
	for (x, y, rx, ry) in ((1790, 1972, 170, 26), (940, 1972, 120, 20), (2460, 1900, 150, 22), (3070, 1900, 130, 20), (1400, 1985, 520, 40), (2780, 1905, 420, 34)):
		c_.save()
		c_.translate(*P(x, y))
		c_.scale(rx * SC, ry * SC)
		c_.arc(0, 0, 1, 0, 2 * math.pi)
		c_.restore()
		c_.set_source_rgba(0, 0, 0, 0.5)
		c_.fill()
	s_.flush()
	_, sh = to_np(s_)
	sh = blur(sh, 14)
	img = img * (1 - sh[..., None] * 0.8)
	s_, c_ = surf()
	c_.set_line_cap(cairo.LINE_CAP_ROUND)
	# brilho do piso polido: faixas verticais sob as lâminas
	for (x, col, w) in ((1930, (0.25, 0.6, 1.0), 70), (2150, (1.0, 0.15, 0.2), 60), (2040, (1.0, 0.95, 0.85), 40)):
		g_ = cairo.LinearGradient(0, P(0, 1420)[1], 0, P(0, 2160)[1])
		g_.add_color_stop_rgba(0, *col, 0.0)
		g_.add_color_stop_rgba(0.15, *col, 0.55)
		g_.add_color_stop_rgba(1, *col, 0.0)
		c_.set_source(g_)
		poly(c_, [(x - w, 1420), (x + w, 1420), (x + w * 2.2, 2160), (x - w * 2.2, 2160)])
		c_.fill()
	s_.flush()
	rf, ra = to_np(s_)
	ysg2 = np.linspace(0, 1, H, dtype=np.float32)[:, None]
	gm2 = np.clip((ysg2 - 0.66) * 30, 0, 1)
	refl = soft_blur(rf * ra[..., None], 30) * gm2[..., None]
	img = img + refl * 0.35

	ambient = np.array(hexc("#3d4a48"), np.float32) * 0.22
	# Sith (mais ao fundo: névoa por cima)
	sc, sa = sith().render(lcol, ldx, ldy, ambient * 0.8)
	sc = facets(sc, sa, 0.0006, 0.10, 3)
	fogc = np.array(hexc("#5f6d68"), np.float32)
	sc = sc * 0.9 + fogc * 0.05
	img = img * (1 - sa[..., None]) + sc * sa[..., None]

	(edge_rgb, ea, wa), glow = blades_layer()
	# lâmina vermelha passa por trás do Jedi; a azul na frente do Sith
	img = img + glow * 0.6
	jc, ja = siegfried().render(lcol, ldx, ldy, ambient)
	jc = facets(jc, ja, 0.0006 / SC / SC * SC * SC, 0.09, 4)
	img = img * (1 - ja[..., None]) + jc * ja[..., None]
	img = img + glow * 0.4
	img = img + clash_flare() + sparks()
	img = img + embers(False)
	img = img + embers(True)
	out = grade(img)
	# núcleos depois da viragem: branco puro com borda saturada
	out = out * (1 - ea[..., None]) + np.clip(edge_rgb / np.maximum(ea[..., None], 1e-3), 0, 1) * ea[..., None]
	out = out * (1 - wa[..., None]) + wa[..., None]
	u8 = (out * 255 + 0.5).astype(np.uint8)
	bgr = cv2.cvtColor(u8, cv2.COLOR_RGB2BGR)
	name = "resolve_duel_preview.png" if PREVIEW else "resolve_duel_4k.png"
	cv2.imwrite(os.path.join(OUTDIR, name), bgr)
	if not PREVIEW:
		ana = cv2.resize(bgr, (2048, 2048), interpolation=cv2.INTER_AREA)
		cv2.imwrite(os.path.join(PK3, "duel.jpg"), ana, [cv2.IMWRITE_JPEG_QUALITY, 92])
	print("ok:", name)


if __name__ == "__main__":
	main()
