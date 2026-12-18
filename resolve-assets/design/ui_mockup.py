#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: prévia (1920x1080) da nova interface dos menus, no estilo da HUD do Resolve.

Só usa o que o módulo ui do jogo consegue desenhar: retângulos, linhas de 1 px,
imagens (losangos e lâminas inclinadas viram texturas) e texto em fonte de atlas.
Fontes (SIL OFL): Rajdhani (títulos e navegação), Inter (texto), JetBrains Mono (números e teclas).

Uso: python3 ui_mockup.py <pasta de saída>
"""
import math
import os
import random
import sys

import cairocffi as cairo

W, H = 1920, 1080
INK = (0.043, 0.059, 0.078)        # #0B0F14
DEEP = (0.024, 0.039, 0.078)       # #060A14
CYAN = (0.247, 0.878, 1.0)         # #3FE0FF
WHITE = (0.949, 0.965, 0.980)      # #F2F6FA
AMBER = (1.0, 0.690, 0.125)        # #FFB020
RED = (1.0, 0.231, 0.306)          # #FF3B4E

DISPLAY = "Rajdhani SemiBold"
DISPLAY_B = "Rajdhani"             # peso bold
TEXT = "Inter"
TEXT_M = "Inter Medium"
MONO = "JetBrains Mono"


class Canvas:
	def __init__(self):
		self.surf = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H)
		self.c = cairo.Context(self.surf)
		self.c.set_antialias(cairo.ANTIALIAS_BEST)
		fo = cairo.FontOptions()
		fo.set_antialias(cairo.ANTIALIAS_GRAY)
		fo.set_hint_style(cairo.HINT_STYLE_SLIGHT)
		self.c.set_font_options(fo)

	def rgba(self, col, a=1.0):
		self.c.set_source_rgba(col[0], col[1], col[2], a)

	def rect(self, x, y, w, h, col, a=1.0):
		self.rgba(col, a)
		self.c.rectangle(x, y, w, h)
		self.c.fill()

	def line(self, x1, y1, x2, y2, col, a=1.0, wdt=1.0):
		self.rgba(col, a)
		self.c.set_line_width(wdt)
		off = 0.5 if wdt % 2 else 0
		self.c.move_to(x1 + off, y1 + off)
		self.c.line_to(x2 + off, y2 + off)
		self.c.stroke()

	def frame(self, x, y, w, h, col, a=1.0):
		self.rgba(col, a)
		self.c.set_line_width(1)
		self.c.rectangle(x + 0.5, y + 0.5, w - 1, h - 1)
		self.c.stroke()

	def blade(self, x, y, w, h, col, a=1.0, slant=None):
		"""lâmina inclinada da HUD (paralelogramo)"""
		s = h if slant is None else slant
		self.rgba(col, a)
		self.c.move_to(x + s, y)
		self.c.line_to(x + w, y)
		self.c.line_to(x + w - s, y + h)
		self.c.line_to(x, y + h)
		self.c.close_path()
		self.c.fill()

	def diamond(self, cx, cy, r, col, a=1.0, fill=True, wdt=1.5):
		self.rgba(col, a)
		self.c.move_to(cx, cy - r)
		self.c.line_to(cx + r, cy)
		self.c.line_to(cx, cy + r)
		self.c.line_to(cx - r, cy)
		self.c.close_path()
		if fill:
			self.c.fill()
		else:
			self.c.set_line_width(wdt)
			self.c.stroke()

	def text(self, x, y, s, size, col, a=1.0, face=TEXT, bold=False, align="l", track=0.0, upper=False):
		"""y é a linha de base. track em fração do tamanho."""
		if upper:
			s = s.upper()
		self.c.select_font_face(face, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
		self.c.set_font_size(size)
		width = self.measure(s, size, face, bold, track)
		if align == "c":
			x -= width / 2
		elif align == "r":
			x -= width
		self.rgba(col, a)
		if track == 0:
			self.c.move_to(x, y)
			self.c.show_text(s)
		else:
			for ch in s:
				self.c.move_to(x, y)
				self.c.show_text(ch)
				x += self.c.text_extents(ch)[4] + track * size
		return width

	def measure(self, s, size, face=TEXT, bold=False, track=0.0):
		self.c.select_font_face(face, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
		self.c.set_font_size(size)
		if track == 0:
			return self.c.text_extents(s)[4]
		return sum(self.c.text_extents(ch)[4] + track * size for ch in s) - track * size

	ARROWS = {"up": (0, -1), "down": (0, 1), "left": (-1, 0), "right": (1, 0)}

	def key(self, x, y, label, h=34, col=WHITE, a=0.9, size=15):
		"""tecla: retângulo fino com o nome em mono; y = topo. Setas são desenhadas (imagem no jogo)."""
		w = h if label in self.ARROWS else max(h, self.measure(label, size, MONO) + 22)
		self.rect(x, y, w, h, INK, 0.65)
		self.frame(x, y, w, h, col, 0.45)
		if label in self.ARROWS:
			dx, dy = self.ARROWS[label]
			cx, cy, r = x + w / 2, y + h / 2, h * 0.2
			px, py = -dy, dx
			self.rgba(col, a)
			self.c.move_to(cx + dx * r, cy + dy * r)
			self.c.line_to(cx - dx * r + px * r, cy - dy * r + py * r)
			self.c.line_to(cx - dx * r - px * r, cy - dy * r - py * r)
			self.c.close_path()
			self.c.fill()
		else:
			self.text(x + w / 2, y + h / 2 + size * 0.36, label, size, col, a, MONO, align="c")
		return w

	def hint_bar(self, hints, y=1010, right=1780):
		x = right
		for keys, label in reversed(hints):
			lw = self.measure(label, 16, TEXT)
			x -= lw
			self.text(x, y + 22, label, 16, WHITE, 0.55)
			x -= 12
			for k in reversed(keys):
				kw = 30 if k in self.ARROWS else max(30, self.measure(k, 14, MONO) + 18)
				x -= kw
				self.key(x, y, k, 30, size=14)
				x -= 6
			x -= 34

	def save(self, path):
		self.surf.write_to_png(path)


def scene(cv, seed=3, dark=0.55):
	"""fundo provisório no lugar do jogo ao vivo / imagem do mapa: céu, pilares, chão."""
	c = cv.c
	g = cairo.LinearGradient(0, 0, 0, H)
	g.add_color_stop_rgb(0, 0.16, 0.20, 0.27)
	g.add_color_stop_rgb(0.45, 0.10, 0.12, 0.15)
	g.add_color_stop_rgb(1, 0.07, 0.07, 0.07)
	c.set_source(g)
	c.paint()
	rnd = random.Random(seed)
	# arquitetura em silhueta
	for i in range(9):
		x = rnd.randint(-100, W)
		w = rnd.randint(80, 260)
		h = rnd.randint(300, 900)
		cv.rect(x, H - h, w, h, (0.05, 0.06, 0.07), 0.55 + rnd.random() * 0.3)
	# luz do céu
	rg = cairo.RadialGradient(1250, 220, 10, 1250, 220, 700)
	rg.add_color_stop_rgba(0, 0.55, 0.62, 0.70, 0.35)
	rg.add_color_stop_rgba(1, 0.55, 0.62, 0.70, 0)
	c.set_source(rg)
	c.paint()
	# chão
	for i in range(40):
		y = 760 + i * 9
		cv.line(0, y, W, y, (0.20, 0.17, 0.13), 0.10)
	cv.rect(0, 0, W, H, DEEP, dark)


def shade_left(cv, x0=0, x1=1100, a=0.85):
	g = cairo.LinearGradient(x0, 0, x1, 0)
	g.add_color_stop_rgba(0, INK[0], INK[1], INK[2], a)
	g.add_color_stop_rgba(1, INK[0], INK[1], INK[2], 0)
	cv.c.set_source(g)
	cv.c.rectangle(0, 0, W, H)
	cv.c.fill()


def vignette(cv):
	rg = cairo.RadialGradient(W / 2, H / 2, 300, W / 2, H / 2, 1250)
	rg.add_color_stop_rgba(0, 0, 0, 0, 0)
	rg.add_color_stop_rgba(1, 0, 0, 0, 0.55)
	cv.c.set_source(rg)
	cv.c.paint()


def emblem(cv, cx, cy, r):
	"""emblema do Resolve: losango da HUD com a lâmina de postura cortando"""
	cv.diamond(cx, cy, r, CYAN, 1, fill=False, wdt=2)
	cv.diamond(cx, cy, r * 0.62, RED, 1)
	cv.blade(cx - r * 1.15, cy - 3, r * 2.3, 6, WHITE, 1, slant=6)


def header(cv, back, title, sub=None):
	kw = cv.key(96, 64, "Esc", 30, size=13)
	cv.text(96 + kw + 12, 85, back, 16, WHITE, 0.55)
	tx = 96 + kw + 12 + cv.measure(back, 16) + 42
	cv.text(tx, 92, title, 46, WHITE, 1, DISPLAY_B, bold=True, track=0.02)
	if sub:
		cv.text(tx + cv.measure(title, 46, DISPLAY_B, True, 0.02) + 24, 90, sub, 17, WHITE, 0.45)


def section(cv, x, y, w, label, col=WHITE):
	cv.text(x, y, label, 17, col, 0.75, DISPLAY, track=0.12, upper=True)
	lw = cv.measure(label.upper(), 17, DISPLAY, track=0.12)
	cv.line(x + lw + 18, y - 6, x + w, y - 6, WHITE, 0.14)


def nav_item(cv, x, y, label, sub=None, active=False, size=40):
	if active:
		cv.diamond(x - 34, y - size * 0.32, 8, CYAN)
		cv.text(x, y, label, size + 6, WHITE, 1, DISPLAY_B, bold=True, track=0.01)
		if sub:
			cv.text(x + 2, y + 30, sub, 17, WHITE, 0.55)
		lw = cv.measure(label, size + 6, DISPLAY_B, True, 0.01)
		cv.blade(x, y + (44 if sub else 14), lw + 30, 4, CYAN, 1, slant=4)
	else:
		cv.text(x, y, label, size, WHITE, 0.62, DISPLAY, track=0.01)


# --------------------------------------------------------------------------- telas

def main_menu(out):
	cv = Canvas()
	scene(cv, 3, 0.35)
	shade_left(cv, 0, 1250, 0.92)
	vignette(cv)
	# marca
	emblem(cv, 132, 118, 30)
	cv.text(186, 104, "STAR WARS", 15, WHITE, 0.6, DISPLAY, track=0.35)
	cv.text(184, 142, "JEDI ACADEMY", 40, WHITE, 1, DISPLAY_B, bold=True, track=0.08)
	cv.text(186, 166, "RESOLVE  ·  COMBATE POR TEMPO", 14, CYAN, 0.9, DISPLAY, track=0.25)
	# navegação
	items = [("Jogar", "Criar partida, duelo com bots ou treino"), ("Servidores", None), ("Personagem", None),
			 ("Configurações", None), ("Resolve", None), ("Sair", None)]
	y = 360
	for i, (lab, sub) in enumerate(items):
		nav_item(cv, 140, y, lab, sub, active=(i == 0))
		y += 104 if i == 0 else 70
	# coluna da direita
	x0, w0 = 1330, 450
	section(cv, x0, 330, w0, "Resolve 0.5.1")
	rows = [("Regras", "Padrão", AMBER), ("Bloqueio perfeito", "150 ms", WHITE), ("Bots", "nível do /addbot", WHITE), ("HUD", "completa + barra central", WHITE)]
	yy = 380
	for k, v, col in rows:
		cv.text(x0, yy, k, 17, WHITE, 0.5)
		cv.text(x0 + w0, yy, v, 17, col, 0.95, TEXT_M, align="r")
		cv.line(x0, yy + 16, x0 + w0, yy + 16, WHITE, 0.07)
		yy += 44
	section(cv, x0, yy + 40, w0, "Último servidor")
	cv.text(x0, yy + 92, "Duelos do Templo", 24, WHITE, 1, DISPLAY_B, bold=True)
	cv.text(x0, yy + 120, "ffa_yavin  ·  6/16 jogadores  ·  ping 38", 16, WHITE, 0.5)
	cv.blade(x0, yy + 146, 150, 40, CYAN, 1, slant=12)
	cv.text(x0 + 75, yy + 172, "ENTRAR", 18, INK, 1, DISPLAY_B, bold=True, align="c", track=0.12)
	# jogador
	cv.diamond(150, 975, 34, WHITE, 0.12)
	cv.diamond(150, 975, 34, CYAN, 0.9, fill=False)
	cv.text(150, 986, "P", 28, WHITE, 1, DISPLAY_B, bold=True, align="c")
	cv.text(204, 968, "Padawan", 22, WHITE, 1, DISPLAY_B, bold=True)
	cv.text(204, 994, "Kyle  ·  sabre azul  ·  estilo Forte", 15, WHITE, 0.5)
	cv.hint_bar([(["up", "down"], "escolher"), (["Enter"], "abrir"), (["F7"], "menu do Resolve")])
	cv.save(os.path.join(out, "1_menu_principal.png"))


def controls(out):
	cv = Canvas()
	scene(cv, 7, 0.55)
	cv.rect(0, 0, W, H, INK, 0.55)
	vignette(cv)
	header(cv, "Menu principal", "Configurações")
	# categorias (esquerda)
	cats = ["Tela", "Gráficos", "Som", "Mouse", "Teclas", "Jogo", "Interface", "Resolve"]
	y = 238
	cv.line(112, 210, 112, 210 + len(cats) * 60, WHITE, 0.12)
	for i, cname in enumerate(cats):
		act = cname == "Teclas"
		if act:
			cv.rect(111, y - 26, 3, 38, CYAN)
		cv.text(140, y, cname, 24, WHITE, 1 if act else 0.55, DISPLAY_B if act else DISPLAY, bold=act, track=0.01)
		y += 60
	# abas de teclas
	tabs = ["Movimento", "Interação", "Armas", "Força 1", "Força 2", "Mouse/Controle", "Outros", "RESOLVE"]
	x = 470
	for t in tabs:
		act = t == "RESOLVE"
		col = AMBER if act else WHITE
		tw = cv.text(x, 196, t, 16, col, 1 if act else 0.5, DISPLAY_B if act else DISPLAY, bold=act, track=0.05, upper=True)
		if act:
			cv.blade(x, 208, tw + 10, 3, AMBER, 1, slant=3)
		x += tw + 22
	cv.line(470, 214, 1290, 214, WHITE, 0.12)
	# linhas
	rows = [("Bloquear (segurar)", ["Mouse 2", "—"]), ("Ataque alternativo", ["Mouse 3", "—"]),
			("Sabre e finta", ["1", "—"]), ("Estilo de luta", ["L", "—"]), ("Menu do Resolve", ["F7", "—"])]
	y = 252
	for i, (lab, keys) in enumerate(rows):
		act = i == 0
		if act:
			cv.rect(470, y, 820, 52, WHITE, 0.06)
			cv.rect(470, y, 3, 52, CYAN)
		cv.text(496, y + 33, lab, 19, WHITE, 1 if act else 0.8, TEXT_M if act else TEXT)
		kx = 1290 - 18
		for k in reversed(keys):
			kw = max(92, cv.measure(k, 15, MONO) + 22)
			kx -= kw
			if k == "—":
				cv.frame(kx, y + 10, kw, 32, WHITE, 0.15)
				cv.text(kx + kw / 2, y + 31, "—", 15, WHITE, 0.3, MONO, align="c")
			else:
				cv.rect(kx, y + 10, kw, 32, INK, 0.7)
				cv.frame(kx, y + 10, kw, 32, CYAN if act else WHITE, 0.8 if act else 0.4)
				cv.text(kx + kw / 2, y + 31, k, 15, WHITE, 1, MONO, align="c")
			kx -= 10
		y += 56
	# botão de teclas recomendadas
	y += 22
	cv.frame(470, y, 820, 50, AMBER, 0.55)
	cv.diamond(498, y + 25, 6, AMBER)
	cv.text(518, y + 32, "Usar teclas recomendadas", 18, AMBER, 1, TEXT_M)
	cv.text(1270, y + 32, "Mouse 2 · Mouse 3 · F7", 15, WHITE, 0.45, MONO, align="r")
	# painel de detalhe (direita)
	x0 = 1360
	cv.rect(x0, 196, 420, 420, INK, 0.72)
	cv.line(x0, 196, x0 + 420, 196, CYAN, 0.9, 2)
	cv.diamond(x0 + 40, 248, 16, CYAN, 1, fill=False, wdt=2)
	cv.blade(x0 + 22, 245, 36, 5, WHITE, 1, slant=5)
	cv.text(x0 + 76, 258, "Bloquear", 30, WHITE, 1, DISPLAY_B, bold=True)
	desc = ["Segure para defender. Solte e aperte de", "novo perto do impacto para um bloqueio", "perfeito: devolve postura a quem atacou."]
	yy = 304
	for l in desc:
		cv.text(x0 + 28, yy, l, 16, WHITE, 0.75)
		yy += 25
	yy += 22
	for k, v in (("Teclas", "Mouse 2"), ("Padrão", "Mouse 2"), ("Console", "+rs_block")):
		cv.text(x0 + 28, yy, k, 15, WHITE, 0.45)
		cv.text(x0 + 150, yy, v, 15, CYAN if k == "Console" else WHITE, 0.9, MONO)
		yy += 34
	cv.text(x0 + 28, 590, "Janela do perfeito: 150 ms (preset Padrão)", 14, AMBER, 0.85)
	cv.hint_bar([(["Enter"], "trocar tecla"), (["Backspace"], "limpar"), (["Tab"], "próximo grupo"), (["Esc"], "voltar")])
	cv.save(os.path.join(out, "2_teclas_aba_resolve.png"))


def ingame(out):
	cv = Canvas()
	scene(cv, 11, 0.15)
	shade_left(cv, 0, 1000, 0.9)
	g = cairo.LinearGradient(1250, 0, W, 0)
	g.add_color_stop_rgba(0, INK[0], INK[1], INK[2], 0)
	g.add_color_stop_rgba(1, INK[0], INK[1], INK[2], 0.85)
	cv.c.set_source(g)
	cv.c.paint()
	# lista
	x = 150
	items = ["Voltar ao jogo", "Equipe e espectador", "Personagem", "Teclas", "Configurações", "Resolve", "Votação", "Sair da partida"]
	y = 300
	for i, lab in enumerate(items):
		act = i == 0
		if act:
			cv.diamond(x - 32, y - 12, 7, CYAN)
			cv.text(x, y, lab, 36, WHITE, 1, DISPLAY_B, bold=True)
			cv.text(x + 2, y + 26, "Esc também volta", 15, WHITE, 0.5)
			cv.blade(x, y + 38, cv.measure(lab, 36, DISPLAY_B, True) + 26, 4, CYAN, 1, slant=4)
			y += 92
		else:
			red = lab.startswith("Sair")
			cv.text(x, y, lab, 30, RED if red else WHITE, 0.85 if red else 0.62, DISPLAY)
			y += 60
	# partida
	x0, w0 = 1360, 420
	cv.text(x0, 300, "Duelos do Templo", 32, WHITE, 1, DISPLAY_B, bold=True)
	cv.text(x0, 328, "ffa_yavin  ·  Duelo  ·  10 pontos", 16, WHITE, 0.5)
	cv.line(x0, 352, x0 + w0, 352, WHITE, 0.14)
	stats = [("7", "seus pontos"), ("2/6", "posição"), ("12:04", "restante")]
	sx = x0
	for v, k in stats:
		cv.text(sx, 412, v, 40, WHITE, 1, MONO)
		cv.text(sx, 440, k, 14, WHITE, 0.45)
		sx += 150
	cv.line(x0, 470, x0 + w0, 470, WHITE, 0.14)
	section(cv, x0, 512, w0, "Regras do Resolve")
	for i, (k, v, col) in enumerate((("Preset", "Hardcore", AMBER), ("Perfeito", "100 ms", WHITE), ("Recuperação", "2 / s", WHITE))):
		cv.text(x0, 556 + i * 38, k, 16, WHITE, 0.5)
		cv.text(x0 + w0, 556 + i * 38, v, 16, col, 0.95, TEXT_M, align="r")
	# HUD do jogo continua visível embaixo (lâminas)
	cv.diamond(130, 1008, 20, RED)
	cv.blade(165, 994, 330, 12, WHITE, 0.95)
	for i in range(5):
		cv.blade(165 + i * 68, 1013, 62, 6, CYAN, 0.95)
	cv.hint_bar([(["up", "down"], "escolher"), (["Enter"], "abrir"), (["Esc"], "voltar ao jogo")])
	cv.save(os.path.join(out, "3_menu_no_jogo.png"))


def resolve_menu(out):
	cv = Canvas()
	scene(cv, 5, 0.2)
	cv.rect(0, 0, W, H, INK, 0.6)
	vignette(cv)
	header(cv, "Voltar", "Resolve", "opções do sistema de combate")
	cats = ["Regras", "HUD", "Teclas", "Tela", "Bots"]
	y = 238
	cv.line(112, 210, 112, 210 + len(cats) * 60, WHITE, 0.12)
	for cname in cats:
		act = cname == "Regras"
		if act:
			cv.rect(111, y - 26, 3, 38, CYAN)
		cv.text(140, y, cname, 24, WHITE, 1 if act else 0.55, DISPLAY_B if act else DISPLAY, bold=act)
		y += 60
	x0, w0 = 470, 820
	section(cv, x0, 220, w0, "Preset de regras")
	opts = [("Treino", "perfeito em 250 ms", False), ("Padrão", "perfeito em 150 ms", False), ("Hardcore", "perfeito em 100 ms", True)]
	bx = x0
	for lab, sub, act in opts:
		bw = 262
		if act:
			cv.rect(bx, 246, bw, 84, AMBER, 0.12)
			cv.frame(bx, 246, bw, 84, AMBER, 0.9)
			cv.blade(bx, 246, 40, 4, AMBER, 1, slant=4)
		else:
			cv.frame(bx, 246, bw, 84, WHITE, 0.22)
		cv.text(bx + 22, 284, lab, 26, AMBER if act else WHITE, 1 if act else 0.8, DISPLAY_B if act else DISPLAY, bold=act)
		cv.text(bx + 22, 310, sub, 14, WHITE, 0.5)
		bx += bw + 17
	section(cv, x0, 382, w0, "Ajustes deste servidor")
	rows = [("Janela do bloqueio perfeito", "100 ms", 0.25), ("Bloqueio normal até", "1500 ms", 0.55),
			("Recuperação da postura", "2 / s", 0.35), ("Golpe decisivo", "+75 %", 0.75)]
	yy = 424
	for lab, val, frac in rows:
		cv.text(x0, yy + 22, lab, 18, WHITE, 0.85)
		sx, sw = x0 + 430, 300
		cv.rect(sx, yy + 15, sw, 2, WHITE, 0.18)
		cv.blade(sx, yy + 12, sw * frac, 8, CYAN, 1, slant=8)
		cv.diamond(sx + sw * frac, yy + 16, 8, WHITE)
		cv.text(x0 + w0, yy + 22, val, 16, WHITE, 1, MONO, align="r")
		yy += 58
	section(cv, x0, yy + 30, w0, "Bots")
	segs = ["nível do /addbot", "Aprendiz", "Cavaleiro", "Mestre"]
	bx = x0
	for i, s in enumerate(segs):
		act = i == 3
		sw = cv.measure(s, 16, TEXT_M) + 40
		if act:
			cv.rect(bx, yy + 56, sw, 40, CYAN, 0.15)
			cv.frame(bx, yy + 56, sw, 40, CYAN, 0.9)
		else:
			cv.frame(bx, yy + 56, sw, 40, WHITE, 0.2)
		cv.text(bx + sw / 2, yy + 82, s, 16, CYAN if act else WHITE, 1 if act else 0.65, TEXT_M, align="c")
		bx += sw + 10
	# detalhe
	x1 = 1360
	cv.rect(x1, 196, 420, 330, INK, 0.72)
	cv.line(x1, 196, x1 + 420, 196, AMBER, 0.9, 2)
	cv.text(x1 + 28, 252, "Hardcore", 30, AMBER, 1, DISPLAY_B, bold=True)
	for i, l in enumerate(["Janela do perfeito menor, postura", "recupera devagar e golpe decisivo", "mais forte. Bots no nível Mestre."]):
		cv.text(x1 + 28, 296 + i * 25, l, 16, WHITE, 0.75)
	cv.text(x1 + 28, 400, "Console", 15, WHITE, 0.45)
	cv.text(x1 + 150, 400, "exec resolve_hardcore", 14, CYAN, 0.9, MONO)
	cv.text(x1 + 28, 434, "Vale para o servidor inteiro.", 14, WHITE, 0.5)
	cv.hint_bar([(["left", "right"], "mudar"), (["Tab"], "próxima seção"), (["Esc"], "voltar")])
	cv.save(os.path.join(out, "4_menu_resolve.png"))


if __name__ == "__main__":
	out = sys.argv[1] if len(sys.argv) > 1 else "."
	os.makedirs(out, exist_ok=True)
	main_menu(out)
	controls(out)
	ingame(out)
	resolve_menu(out)
	print("ok")
