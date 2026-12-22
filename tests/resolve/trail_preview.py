#!/usr/bin/env python3
"""RESOLVE: desenha quadros do rastro com o código do jogo (cg_resolve_trail.c) e as texturas do pk3.
Uso: python3 tests/resolve/trail_preview.py <rs_trail_test> <saída.png>"""
import os, struct, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
G = os.path.join(ROOT, "resolve-assets", "pk3", "gfx", "rs")
tmp = tempfile.mkdtemp()
with open(tmp + "/t.raw", "wb") as f:
	for n in ("saber_glow", "saber_core", "saber_edge", "saber_edgecore"):
		im = Image.open(os.path.join(G, n + ".png")).convert("RGBA")
		f.write(struct.pack("<ii", *im.size) + im.tobytes())
B, R, V = ("0.10", "0.32", "1"), ("1", "0.09", "0.07"), ("0", "1", "0.78")
cells = [[("Resolve", 125, B, 105, 2), ("Resolve, 30 fps", 30, B, 105, 2), ("Resolve", 125, R, 75, 2)],
		 [("Preciso", 125, B, 105, 3), ("Preciso, 30 fps", 30, B, 105, 3), ("Preciso", 125, R, 75, 3)]]
W, H = 640, 560
out = Image.new("RGB", (W * 3, H * 2))
d = ImageDraw.Draw(out)
font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 24)
for y, row in enumerate(cells):
	for x, (label, fps, c, t, st) in enumerate(row):
		subprocess.check_call([sys.argv[1], tmp + "/t.raw", tmp + "/o.ppm", str(fps), *c, str(t), str(st)])
		out.paste(Image.open(tmp + "/o.ppm"), (x * W, y * H))
		d.text((x * W + 18, y * H + 14), label, fill=(220, 225, 230), font=font)
out.save(sys.argv[2])
