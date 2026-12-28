#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE 1.3.3: ícones em traço dos poderes, armas, itens e avisos (desenho próprio).

Uma imagem só, gfx/rs/icons.png, de 8 x 8 casas de 128 pixels. A casa de cada ícone é a
de codemp/ui/rs_icons.h, gerado aqui. Cada desenho cabe num quadrado de 48 x 48; a borda
da casa fica vazia para as versões reduzidas não misturarem vizinhos.

Uso: python3 resolve-assets/gen_icons.py [prévia.png]
"""
import os
import re
import sys

import cairo
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CELL, GRID, PAD = 128, 8, 10
SHIELD = "M24 8L38 14V26Q36 36 24 41Q12 36 10 26V14Z"
PEOPLE = "M7 33Q8 24 17 24Q22 24 24 27Q26 24 31 24Q40 24 41 33"
# nome: (caminho no formato do SVG, círculos [x, y, raio, cheio?], partes cheias)
FORCE = [
	("heal", "M19 9H29V19H39V29H29V39H19V29H9V19H19Z", [], ""),
	("jump", "M24 34V9M13 20L24 9L35 20M13 41H35", [], ""),
	("speed", "M9 13L20 24L9 35M22 13L33 24L22 35M35 13L42 20", [], ""),
	("push", "M9 24H30M21 13L32 24L21 35M39 10V38", [], ""),
	("pull", "M39 24H18M27 13L16 24L27 35M9 10V38", [], ""),
	("mind", "M13 41Q13 31 24 31Q35 31 35 41M39 9Q44 18 39 27M9 9Q4 18 9 27", [(24, 18, 8, 0)], ""),
	("grip", "M14 25V15Q14 12 17 12Q20 12 20 15V23M20 21V10Q20 7 23 7Q26 7 26 10V21M26 21V12Q26 9 29 9Q32 9 32 12V24M32 19Q32 15 35 15Q38 15 38 19V29Q38 41 27 41H23Q16 41 13 35L8 27Q7 23 10 23Q13 23 14 26", [], ""),
	("lightning", "M28 6L12 27H23L19 42L36 20H25Z", [], ""),
	("rage", "M25 6Q37 17 36 29Q35 41 24 42Q13 41 12 30Q12 23 18 18Q19 25 23 25Q28 18 25 6ZM24 42Q18 38 19 33Q20 30 24 28Q28 32 29 35Q29 40 24 42", [], ""),
	("protect", SHIELD + "M24 15V34M17 24H31", [], ""),
	("absorb", "M24 6L41 24L24 42L7 24Z", [], "M24 16L32 24L24 32L16 24Z"),
	("teamheal", PEOPLE + "M24 31V43M18 37H30", [(17, 14, 6, 0), (31, 14, 6, 0)], ""),
	("teamforce", PEOPLE, [(17, 14, 6, 0), (31, 14, 6, 0)], "M24 30L31 37L24 44L17 37Z"),
	("drain", "M24 6Q37 21 37 29Q37 41 24 41Q11 41 11 29Q11 21 24 6ZM24 18V33M18 27L24 33L30 27", [], ""),
	("sense", "M5 24Q24 5 43 24Q24 43 5 24Z", [(24, 24, 7, 0), (24, 24, 2.6, 1)], ""),
	("saberattack", "M10 38L36 12M8 30L18 40M12 8Q36 6 41 32M34 28L41 33L44 25", [], ""),
	("saberdefense", SHIELD + "M17 32L33 14M15 27L22 34", [], ""),
	("saberthrow", "M15 33L33 15M41 22Q42 40 24 40M7 26Q6 8 24 8M19 3L25 8L19 13M29 35L23 40L29 45", [], ""),
]
WEAPON = [
	("none", "", [], ""),
	("stunbaton", "M8 40L30 18M26 14L34 22L38 10ZM12 32L16 36M41 6L45 3M42 15L46 16M33 5L32 1", [], ""),
	("melee", "M14 16H33Q39 16 39 22V31Q39 38 32 38H20Q10 38 10 28V20Q10 16 14 16ZM18 16V25M25 16V25M32 16V25M10 28H25", [], ""),
	("saber", "M8 34L14 40L26 28L20 22ZM13 29L19 35M22 19L39 2M29 26L46 9M39 2Q46 2 46 9", [], ""),
	("dl44", "M5 17H33V24H24L22 29H17L14 40H6L9 25H5ZM33 19H43V22H33M11 13H27V17", [], ""),
	("e11", "M4 18H30V26H21L18 37H11L14 26H8L4 31ZM30 20H44V24H30M12 14H27V18M23 26V35H28V26", [], ""),
	("disruptor", "M3 21H26V28H18L15 37H9L11 28H3ZM26 23H45V26H26M12 14H28V18H12ZM16 18V21M24 18V21", [], ""),
	("bowcaster", "M5 24H34L40 20M5 24V32H13L17 24M34 24L40 28M33 8Q44 18 44 24Q44 30 33 40M33 8L25 24L33 40", [], ""),
	("repeater", "M4 17H28V29H20L17 39H10L13 29H4ZM28 19H42M28 23H42M28 27H42M42 16V30M10 13H22V17", [], ""),
	("demp2", "M4 19H21V28H15L13 37H7L9 28H4ZM21 17H29V30H21ZM29 23H33", [(38, 23.5, 5.5, 0)], ""),
	("flechette", "M4 18H29V29H20L17 39H10L13 29H4ZM29 18L43 13V34L29 29M36 16V31", [], ""),
	("rocket", "M7 18H34L44 24L34 30H7ZM7 18L3 13M7 30L3 35M17 30L14 40H21L24 30M34 18V30", [], ""),
	("thermal", "M19 16V9H29V16M11 28H37", [(24, 28, 13, 0), (24, 28, 3.6, 1)], ""),
	("tripmine", "M8 40H40L35 29H13ZM24 29V21M24 17V13M24 9V5M16 23L20 19M32 23L28 19", [], ""),
	("detpack", "M8 15H40V40H8ZM8 23H40M17 15V8H31V15", [(24, 32, 3.6, 1)], ""),
	("concussion", "M3 17H33V30H21L18 40H11L14 30H3ZM33 19H45V28H33M9 12H27V17M39 19V28", [], ""),
	("bryar", "M6 16H42V24H22L18 38H9L13 24H6ZM29 16V11H36V16", [], ""),
	("emplaced", "M5 17H25V28H5ZM25 20H45M25 25H45M15 28V33L6 43M15 33L24 43", [], ""),
	("turret", "M12 14H30V26H12ZM30 20H44M21 26V32M10 43L21 32L32 43M16 14V8H26V14", [], ""),
]
ITEM = [
	("none", "", [], ""),
	("seeker", "M24 7V13M24 35V41M7 24H13M35 24H41", [(24, 24, 11, 0), (24, 24, 4, 1)], ""),
	("forcefield", "M9 42V6M39 42V6M9 13H39M9 21H39M9 29H39M9 37H39", [], ""),
	("bacta", "M15 13H33V42H15ZM19 13V7H29V13M24 20V34M17 27H31", [], ""),
	("bactabig", "M8 13H40V42H8ZM17 13V7H31V13M24 18V37M14 27.5H34", [], ""),
	("binoculars", "M9 25L14 9H21V26M39 25L34 9H27V26M21 16H27", [(14, 32, 8, 0), (34, 32, 8, 0)], ""),
	("sentry", "M24 5L35 14H13ZM16 14V26H32V14M32 20H44M24 26V33M11 43L24 33L37 43", [], ""),
	("jetpack", "M10 13Q16 3 22 13V30H10ZM26 13Q32 3 38 13V30H26ZM22 18H26M12 35L16 44L20 35M28 35L32 44L36 35", [], ""),
	("healthdisp", "M11 6H37V42H11ZM24 12V26M17 19H31M17 34H31", [], ""),
	("ammodisp", "M11 6H37V42H11ZM18 13V26M24 13V26M30 13V26M17 34H31", [], ""),
	("eweb", "M5 17H24V27H5ZM24 22H45M38 18V26M15 27L6 43M15 27L24 43M15 27V43", [], ""),
	("cloak", "M12 42Q12 28 24 28Q36 28 36 42M7 40L41 8", [(24, 16, 8, 0)], ""),
]
MISC = [
	("flag", "M13 44V5M13 8H38L31 17L38 26H13", [], ""),
	("light", "M24 4V10M24 38V44M4 24H10M38 24H44M10 10L14 14M34 34L38 38M38 10L34 14M14 34L10 38", [(24, 24, 8.5, 0)], ""),
	("dark", "M31 7Q15 9 15 24Q15 39 31 41Q21 46 12 37Q3 27 10 14Q18 3 31 7Z", [], ""),
	("boon", "M24 5L42 24L24 43L6 24ZM24 15V33M15 24H33", [], ""),
	("ysalamiri", "M12 36L36 12", [(24, 24, 17, 0)], ""),
	("clock", "M24 13V24L32 29", [(24, 24, 17, 0)], ""),
	("skull", "M10 22Q10 6 24 6Q38 6 38 22V29L33 32V41H15V32L10 29ZM21 41V36M27 41V36", [(18, 22, 3.4, 1), (30, 22, 3.4, 1)], ""),
	("chat", "M7 9H41V32H23L14 41V32H7Z", [], ""),
	("lock", "M11 21H37V41H11ZM16 21V15Q16 7 24 7Q32 7 32 15V21", [(24, 31, 3, 1)], ""),
	("missile", "M24 4Q32 12 32 22V34H16V22Q16 12 24 4ZM16 26L9 35V40L16 35M32 26L39 35V40L32 35M20 39V44M28 39V44", [], ""),
	("ammo", "M12 42V18Q12 9 16 6Q20 9 20 18V42ZM28 42V18Q28 9 32 6Q36 9 36 18V42ZM12 34H20M28 34H36", [], ""),
	("eye", "M5 24Q24 5 43 24Q24 43 5 24Z", [(24, 24, 7, 0)], ""),
]
SETS = (("FORCE", FORCE), ("WEAPON", WEAPON), ("ITEM", ITEM), ("MISC", MISC))


def path(cr, d):
	tok = re.findall(r"[MLHVQCZ]|-?\d+\.?\d*", d)
	i, cmd, x, y = 0, None, 0.0, 0.0
	def num():
		nonlocal i
		i += 1
		return float(tok[i - 1])
	while i < len(tok):
		if tok[i].isalpha():
			cmd = tok[i]
			i += 1
			if cmd == "Z":
				cr.close_path()
				x, y = cr.get_current_point()
				continue
		if cmd == "M":
			x, y = num(), num()
			cr.move_to(x, y)
			cmd = "L"
		elif cmd == "L":
			x, y = num(), num()
			cr.line_to(x, y)
		elif cmd == "H":
			x = num()
			cr.line_to(x, y)
		elif cmd == "V":
			y = num()
			cr.line_to(x, y)
		elif cmd == "Q":
			a, b, u, v = num(), num(), num(), num()
			cr.curve_to(x + (a - x) * 2 / 3, y + (b - y) * 2 / 3, u + (a - u) * 2 / 3, v + (b - v) * 2 / 3, u, v)
			x, y = u, v


def draw(cr, icon):
	_, d, circles, solid = icon
	cr.set_line_width(2.7)
	cr.set_line_join(cairo.LINE_JOIN_MITER)
	cr.set_miter_limit(3)
	cr.set_line_cap(cairo.LINE_CAP_BUTT)
	path(cr, d)
	cr.stroke()
	for x, y, r, full in circles:
		cr.new_sub_path()
		cr.arc(x, y, r, 0, 6.2832)
		cr.fill() if full else cr.stroke()
	if solid:
		path(cr, solid)
		cr.fill()


def main():
	n = CELL * GRID
	s = cairo.ImageSurface(cairo.FORMAT_A8, n, n)
	cr = cairo.Context(s)
	header = ["// RESOLVE: gerado por resolve-assets/gen_icons.py — não editar à mão.", "#pragma once", "",
			  "// casa de cada desenho em gfx/rs/icons (8 x 8); as três primeiras listas seguem FP_*, WP_* e HI_*"]
	at = 0
	for name, icons in SETS:
		header.append("#define RS_ICON_%s\t\t%d" % (name, at))
		for k, icon in enumerate(icons):
			if name == "MISC":
				header.append("#define RS_ICON_%s\t\t%d" % (icon[0].upper(), at))
			cr.save()
			cr.translate(at % GRID * CELL + PAD, at // GRID * CELL + PAD)
			cr.scale((CELL - 2 * PAD) / 48.0, (CELL - 2 * PAD) / 48.0)
			draw(cr, icon)
			cr.restore()
			at += 1
	assert at <= GRID * GRID, at
	s.flush()
	a = np.ndarray((n, n), np.uint8, s.get_data(), strides=(s.get_stride(), 1)).copy()
	im = np.full((n, n, 4), 255, np.uint8)
	im[..., 3] = a
	Image.fromarray(im, "RGBA").save(os.path.join(HERE, "pk3", "gfx", "rs", "icons.png"))
	with open(os.path.join(ROOT, "codemp", "ui", "rs_icons.h"), "w", encoding="utf-8") as f:
		f.write("\n".join(header) + "\n")
	with open(os.path.join(HERE, "pk3", "shaders", "rs_icons.shader"), "w", newline="\r\n") as f:
		f.write("// RESOLVE: gerado por resolve-assets/gen_icons.py\n\ngfx/rs/icons\n{\n\tnopicmip\n\tnoTC\n\t{\n\t\tclampmap gfx/rs/icons.png\n"
				"\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n\t\trgbGen vertex\n\t\talphaGen vertex\n\t}\n}\n")
	if len(sys.argv) > 1:
		Image.fromarray(np.stack([(a * .95 + 13).clip(0, 255).astype(np.uint8)] * 3, -1)).save(sys.argv[1])
	print("ícones: %d de %d casas" % (at, GRID * GRID))


if __name__ == "__main__":
	main()
