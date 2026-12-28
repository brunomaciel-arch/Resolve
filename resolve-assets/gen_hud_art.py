#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE 1.3.3: formas da HUD e da interface refinadas (codemp/ui/rs_draw.c).

Cada forma ocupa a imagem de ponta a ponta, em branco com transparência: a cor vem do
código. As bordas saem lisas porque o motor escolhe a versão reduzida mais próxima do
tamanho pedido (mipmaps) e mistura as duas.

rsd_line guarda, uma embaixo da outra, faixas de 2 a 24 texels de altura com a primeira e
a última linha transparentes: o código usa a faixa do tamanho do traço na tela, e a borda
tem sempre 1 pixel de suavização, em qualquer resolução.

Saída: resolve-assets/pk3/gfx/rs/rsd_*.png e shaders/rs_draw.shader
Uso: python3 resolve-assets/gen_hud_art.py
"""
import math
import os

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "pk3", "gfx", "rs")
SHADER = os.path.join(HERE, "pk3", "shaders", "rs_draw.shader")
SS = 8
shaders = ["// RESOLVE: gerado por resolve-assets/gen_hud_art.py", ""]


def save(alpha, name, mip=True, rgb=255):
	a = np.clip(alpha, 0, 1)
	im = np.empty(a.shape + (4,), np.uint8)
	im[..., :3] = rgb
	im[..., 3] = np.round(a * 255)
	Image.fromarray(im, "RGBA").save(os.path.join(OUT, name + ".png"))
	shaders.extend(["gfx/rs/" + name, "{", "\tnopicmip", "\tnoTC"] + ([] if mip else ["\tnomipmaps"]) +
				   ["\t{", "\t\tclampmap gfx/rs/%s.png" % name, "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA",
					"\t\trgbGen vertex", "\t\talphaGen vertex", "\t}", "}", ""])


def shape(n, inside):
	"""inside(x, y) em 0..1 -> bool, com SS x SS amostras por texel"""
	c = (np.arange(n * SS) + 0.5) / (n * SS)
	x, y = np.meshgrid(c, c)
	return inside(x, y).astype(np.float32).reshape(n, SS, n, SS).mean((1, 3))


def grid(w, h):
	return np.meshgrid((np.arange(w) + 0.5) / w, (np.arange(h) + 0.5) / h)


def vehicles():
	"""desenhos próprios de speeder e nave (rs_hudVehicle 2), dos originais de 1200 px em art/vehicles"""
	src = os.path.join(HERE, "art", "vehicles")
	for f in sorted(os.listdir(src)):
		im = Image.open(os.path.join(src, f)).convert("RGBa").resize((256, 256), Image.LANCZOS).convert("RGBA")
		name = "veh_" + f[:-4]
		im.save(os.path.join(OUT, name + ".png"))
		shaders.extend(["gfx/rs/" + name, "{", "\tnopicmip", "\tnoTC", "\t{", "\t\tclampmap gfx/rs/%s.png" % name,
						"\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA", "\t\trgbGen vertex", "\t\talphaGen vertex", "\t}", "}", ""])


def main():
	save(shape(64, lambda x, y: abs(x - .5) + abs(y - .5) <= .5), "rsd_dia")
	save(shape(64, lambda x, y: x + y >= 1), "rsd_cap")			# ponta esquerda da lâmina "/"
	save(shape(64, lambda x, y: x + y <= 1), "rsd_cap2")		# ponta direita
	save(shape(256, lambda x, y: (x - .5) ** 2 + (y - .5) ** 2 <= .25), "rsd_disc")
	save(shape(64, lambda x, y: abs(x - .5) <= y * .5), "rsd_tri")	# seta para cima
	save(shape(64, lambda x, y: abs(y - .5) <= (1 - x) * .5), "rsd_trir")	# para a direita
	# seta do jogador no radar
	save(shape(64, lambda x, y: (abs(x - .5) <= y * .5) & (y <= 1 - (0.5 - abs(x - .5)) * .5)), "rsd_ship")
	# véu de leitura: escuro no meio, some para fora
	x, y = grid(128, 128)
	d = np.sqrt((x - .5) ** 2 + (y - .5) ** 2) * 2
	save(np.clip(1 - d, 0, 1) ** 1.15, "rsd_veil", mip=False)
	save(np.where(d < .55, 1 - d / .55 * .38, np.clip((1 - d) / .45, 0, 1) * .62), "rsd_plate", mip=False)
	# borda da tela (flash do perfeito, dano): forte no fio, some em ~8% da altura
	x, y = grid(512, 256)
	px = np.minimum(x, 1 - x) * 1920
	py = np.minimum(y, 1 - y) * 1080
	near = np.sqrt(np.clip(1 - px / 110, 0, 1) ** 2.6 + np.clip(1 - py / 110, 0, 1) ** 2.6)
	save(np.clip(near, 0, 1), "rsd_edge", mip=False)
	near = np.sqrt(np.clip(1 - px / 620, 0, 1) ** 4 + np.clip(1 - py / 420, 0, 1) ** 4)
	save(np.clip(near, 0, 1), "rsd_tint", mip=False)	# tinta de estado (Fúria, Absorver...)
	# gradientes: cheio de um lado
	g = np.linspace(1, 0, 256, dtype=np.float32)
	save(np.repeat(g[None, :], 8, 0), "rsd_gradh", mip=False)
	save(np.repeat(g[:, None], 8, 1), "rsd_gradv", mip=False)
	# feixe do radar: setor de -36 a +36 graus, mais claro na ponta
	def beam(x, y):
		dx, dy = x - .5, .5 - y
		return (np.abs(np.arctan2(dx, np.maximum(dy, 1e-6))) <= .62) & (dy > 0) & (dx * dx + dy * dy <= .25)
	save(shape(256, beam), "rsd_beam")
	# luneta: escuro fora do círculo (raio de 1 / 1,28 da meia imagem), com a borda interna suave
	x, y = grid(512, 512)
	d = np.sqrt((x - .5) ** 2 + (y - .5) ** 2) / (.5 / 1.28)
	save(np.clip((d - .90) / .10, 0, 1) ** 2.2, "rsd_scope", mip=False)
	vehicles()
	# linhas
	h, a = 0, np.zeros((512, 8), np.float32)
	for n in range(2, 31):
		a[h + 1:h + n - 1] = 1 if n > 2 else 0
		if n == 2:
			a[h:h + 2] = .5
		h += n
	assert h <= 512
	save(a, "rsd_line", mip=False)
	save(a.T, "rsd_linev", mip=False)	# deitada: o ui não gira imagens e desenha traços inclinados linha por linha
	with open(SHADER, "w", newline="\r\n") as f:
		f.write("\n".join(shaders))
	print("formas:", len([s for s in shaders if s.startswith("gfx/")]))


if __name__ == "__main__":
	main()
