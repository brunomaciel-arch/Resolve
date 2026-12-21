"""Imagem de compartilhamento (1280x640): cena do jogo à direita, marca à esquerda."""
import sys

import cairo
import cv2
import numpy as np

src = cv2.imread(sys.argv[1])			# 1280x640, duelo à direita (make_trailer.py prepara)
out = sys.argv[2]
img = cv2.cvtColor(src, cv2.COLOR_BGR2RGB).astype(np.float32) / 255
xs = np.linspace(0, 1, 1280)[None, :, None]
img *= np.clip(1.0 - 0.9 * np.clip((0.55 - xs) / 0.55, 0, 1) ** 0.8, 0, 1)
a = (np.clip(img, 0, 1) * 255).astype(np.uint8)
buf = np.zeros((640, 1280, 4), np.uint8)
buf[..., 0], buf[..., 1], buf[..., 2], buf[..., 3] = a[..., 2], a[..., 1], a[..., 0], 255
s = cairo.ImageSurface(cairo.FORMAT_ARGB32, 1280, 640)
c = cairo.Context(s)
c.set_source_surface(cairo.ImageSurface.create_for_data(memoryview(buf), cairo.FORMAT_ARGB32, 1280, 640), 0, 0)
c.paint()


def text(x, y, t, size, col, face="Rajdhani", bold=True, track=0.12):
	c.select_font_face(face, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
	c.set_font_size(size)
	c.set_source_rgba(*col)
	for ch in t:
		c.move_to(x, y)
		c.show_text(ch)
		x += c.text_extents(ch).x_advance + track * size


cx, cy = 128, 214
c.set_line_width(5)
c.set_source_rgba(0.25, 0.88, 1, 1)
c.move_to(cx, cy - 40); c.line_to(cx + 40, cy); c.line_to(cx, cy + 40); c.line_to(cx - 40, cy); c.close_path(); c.stroke()
c.set_source_rgba(1, 0.23, 0.31, 1)
c.move_to(cx, cy - 23); c.line_to(cx + 23, cy); c.line_to(cx, cy + 23); c.line_to(cx - 23, cy); c.close_path(); c.fill()
g = cairo.LinearGradient(cx + 54, 0, cx + 330, 0)
g.add_color_stop_rgba(0, 0.25, 0.88, 1, 0.95)
g.add_color_stop_rgba(1, 0.25, 0.88, 1, 0)
c.set_source(g)
c.rectangle(cx + 54, cy - 1.5, 276, 3)
c.fill()
text(76, 352, "RESOLVE", 96, (0.95, 0.97, 0.98, 1), track=0.14)
text(80, 398, "TIMED SABER COMBAT", 24, (0.25, 0.88, 1, 1), track=0.22)
text(80, 436, "FOR STAR WARS · JEDI ACADEMY", 18, (1, 1, 1, 0.6), track=0.18)
text(80, 560, "Built on OpenJK  ·  GPLv2", 16, (1, 1, 1, 0.45), face="Inter", bold=False, track=0)
s.write_to_png(out)
