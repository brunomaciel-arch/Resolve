#!/usr/bin/env python3
"""
Fotos das telas de conexão e de carregamento (gfx/rs/load/photo1.jpg, photo2.jpg...).

Origem: fotos do Photo mode, 1920x1080, em resolve-assets/art/load. A lista PHOTOS diz a ordem e o
enquadramento de cada uma: o texto fica embaixo, à esquerda, e a dica embaixo, à direita, então o
assunto sobe e vai para o centro ou a direita.

Acabamento: tira a marca do canto e o ruído do JPEG, amplia, devolve a nitidez, fecha as sombras no
azul-escuro da interface, segura os brancos estourados do sabre e escurece um pouco as bordas.
A imagem é gravada em 2048x2048 (potência de dois, o que o motor pede) e a tela a desenha em 16:9.

Uso: python3 resolve-assets/art/gen_load_photos.py [pasta das fotos] [saída]
"""
import glob
import os
import sys

import cv2
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "load")
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, "..", "pk3", "gfx", "rs", "load")

# arquivo, zoom, centro do recorte (0 a 1), ajuste de brilho
PHOTOS = [
	("clash", 1.00, 0.50, 0.50, 1.00),
	("window", 1.05, 0.50, 0.45, 1.06),
	("guard", 1.08, 0.42, 0.40, 1.08),
	("flash", 1.04, 0.45, 0.40, 0.92),
	("cross", 1.00, 0.50, 0.50, 0.92),
	("shot", 1.00, 0.50, 0.50, 1.00),
	("run", 1.00, 0.50, 0.50, 0.94),
	("station", 1.04, 0.50, 0.50, 1.06),
	("aim", 1.00, 0.50, 0.50, 1.00),
	("raised", 1.00, 0.50, 0.50, 0.96),
	("swing", 1.00, 0.50, 0.50, 0.94),
	# fotos com faixas de cinema: as faixas saem e o centro escolhe o trecho 16:9
	("sky", 1.00, 0.60, 0.50, 0.88),
	("corridor", 1.00, 0.37, 0.50, 0.90),
	("burst", 1.00, 0.40, 0.50, 0.88),
	("above", 1.00, 0.35, 0.50, 1.00),
	("wall", 1.00, 0.35, 0.50, 0.96),
	("arch", 1.00, 0.47, 0.50, 0.94),
	("sweep", 1.00, 0.12, 0.50, 0.92),
	("duck", 1.00, 0.20, 0.50, 0.96),
]
INK = np.array([24, 19, 14], np.float32)	# BGR do fundo da interface


def finish(path, zoom, cx, cy, gain):
	im = cv2.imread(path)
	lit = np.where(im.max(2).max(1) > 24)[0]	# faixas pretas do Photo mode ("Faixas de cinema")
	if lit[0] > 8:
		im = im[lit[0] + 2:lit[-1] - 1]
	h, w = im.shape[:2]
	k = w / 1920.0
	mark = np.zeros((h, w), np.uint8)	# a marca "RESOLVE" que o Photo mode põe no canto
	cv2.rectangle(mark, (int(1727 * k), int(h - 60 * k)), (int(1896 * k), int(h - 24 * k)), 255, -1)
	im = cv2.inpaint(im, mark, 5, cv2.INPAINT_TELEA)
	im = cv2.fastNlMeansDenoisingColored(im, None, 2, 3, 5, 15)

	cw, ch = w / zoom, w / zoom * 9 / 16
	if ch > h / zoom:
		cw, ch = h / zoom * 16 / 9, h / zoom
	x0, y0 = (w - cw) * cx, (h - ch) * cy
	im = im[round(y0):round(y0 + ch), round(x0):round(x0 + cw)]
	im = cv2.resize(im, (2560, 1440), interpolation=cv2.INTER_LANCZOS4)
	im = cv2.addWeighted(im, 1.45, cv2.GaussianBlur(im, (0, 0), 1.6), -0.45, 0)
	im = cv2.addWeighted(im, 1.16, cv2.GaussianBlur(im, (0, 0), 36), -0.16, 0)	# volume

	f = im.astype(np.float32) / 255.0
	bright = np.clip((f.min(2, keepdims=True) - 0.6) / 0.35, 0, 1)	# o brilho muda a cena, não o branco da lâmina
	f *= gain + (1.0 - gain) * bright
	f = np.where(f > 0.86, 0.86 + 0.14 * np.tanh((f - 0.86) / 0.10), f)	# brancos estourados com degradê
	lum = (f @ np.array([0.114, 0.587, 0.299], np.float32))[..., None]
	f = f + (f - lum) * 0.06
	shadow = np.clip(1.0 - lum / 0.45, 0, 1) ** 1.5
	f = f * (1 - 0.30 * shadow) + (INK / 255.0) * 0.30 * shadow
	y, x = np.mgrid[-1:1:1440j, -1:1:2560j].astype(np.float32)
	f *= (1.0 - 0.26 * np.clip((x * x * 0.8 + y * y * 0.8) - 0.35, 0, 1))[..., None]
	noise = np.random.default_rng(7).normal(0, 0.0035, f.shape[:2]).astype(np.float32)	# sem faixas nos escuros
	return cv2.resize(np.clip((f + noise[..., None]) * 255.0 + 0.5, 0, 255).astype(np.uint8), (2048, 2048), interpolation=cv2.INTER_AREA)


def main():
	os.makedirs(OUT, exist_ok=True)
	for old in glob.glob(os.path.join(OUT, "*.jpg")):
		os.remove(old)
	n = 0
	for name, *how in PHOTOS:
		src = [p for p in glob.glob(os.path.join(SRC, name + ".*"))]
		if not src:
			print("falta", name)
			continue
		n += 1
		dst = os.path.join(OUT, "photo%d.jpg" % n)
		cv2.imwrite(dst, finish(src[0], *how), [cv2.IMWRITE_JPEG_QUALITY, 90, cv2.IMWRITE_JPEG_SAMPLING_FACTOR, cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
		print(os.path.basename(dst), name, os.path.getsize(dst) // 1024, "KB")


if __name__ == "__main__":
	main()
