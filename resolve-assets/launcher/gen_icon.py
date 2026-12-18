#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: ícone do Resolve.exe (o emblema do mod: losango ciano, núcleo vermelho e lâmina).

Desenhado em cada tamanho (não reduzido de um grande) para ficar nítido também em 16 px.
Uso: python3 resolve-assets/launcher/gen_icon.py
Saída: resolve-assets/launcher/resolve.ico
"""
import io
import os
import struct

import cairo

HERE = os.path.dirname(os.path.abspath(__file__))
INK = (0.043, 0.059, 0.078)
CYAN = (0.247, 0.878, 1.0)
WHITE = (0.949, 0.965, 0.980)
RED = (1.0, 0.231, 0.306)
SIZES = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)


def draw(n):
	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, n, n)
	c = cairo.Context(s)
	c.set_antialias(cairo.ANTIALIAS_BEST)
	# placa escura com cantos cortados (mesma linguagem dos painéis)
	k = n * 0.16
	c.move_to(k, 0); c.line_to(n, 0); c.line_to(n, n - k); c.line_to(n - k, n); c.line_to(0, n); c.line_to(0, k); c.close_path()
	c.set_source_rgb(*INK)
	c.fill()
	cx = cy = n / 2
	r = n * 0.36
	lw = max(1.0, n * 0.055)
	if n <= 20:
		r = n * 0.40
	c.set_line_width(lw)
	c.set_source_rgb(*CYAN)
	c.move_to(cx, cy - r); c.line_to(cx + r, cy); c.line_to(cx, cy + r); c.line_to(cx - r, cy); c.close_path()
	c.stroke()
	q = r * 0.55
	c.set_source_rgb(*RED)
	c.move_to(cx, cy - q); c.line_to(cx + q, cy); c.line_to(cx, cy + q); c.line_to(cx - q, cy); c.close_path()
	c.fill()
	# lâmina atravessando, inclinada como nos títulos
	h = max(1.0, n * 0.045)
	L = r * 1.28
	sl = n * 0.05
	c.set_source_rgb(*WHITE)
	c.move_to(cx - L + sl, cy - h); c.line_to(cx + L, cy - h); c.line_to(cx + L - sl, cy + h); c.line_to(cx - L, cy + h); c.close_path()
	c.fill()
	buf = io.BytesIO()
	s.write_to_png(buf)
	return buf.getvalue()


def main():
	imgs = [(n, draw(n)) for n in SIZES]
	head = struct.pack("<HHH", 0, 1, len(imgs))
	off = 6 + 16 * len(imgs)
	dirs, data = b"", b""
	for n, png in imgs:
		d = n if n < 256 else 0
		dirs += struct.pack("<BBBBHHII", d, d, 0, 0, 1, 32, len(png), off + len(data))
		data += png
	with open(os.path.join(HERE, "resolve.ico"), "wb") as f:
		f.write(head + dirs + data)
	with open(os.path.join(HERE, "icon_preview.png"), "wb") as f:
		f.write(imgs[-1][1])
	print("ok: resolve.ico,", len(imgs), "tamanhos")


if __name__ == "__main__":
	main()
