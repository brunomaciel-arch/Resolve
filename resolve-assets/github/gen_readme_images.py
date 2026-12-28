"""
RESOLVE — imagens do repositório (README do GitHub)

Gera em docs/images/:
  banner.png            faixa com a marca, para o topo do README
  social-preview-logo.png 1280x640, versão só com a marca (a principal, social-preview.png, vem do make_trailer.py)
  timing.png            diagrama da janela do bloqueio
  hud.png               elementos da HUD (desenhados pelo teste da HUD, com as fontes do mod)
  menu_*.jpg            menus desenhados pelo código de verdade dos menus (fora do jogo)
  trail.jpg             os dois rastros do sabre, desenhados pelo código do jogo (rs_trail_test)

Os menus e a HUD são desenhados fora do jogo pelos mesmos programas dos
testes (tests/resolve). O fundo dos menus, no jogo, é a foto do mapa; aqui
entra um fundo escuro neutro.

Uso (na raiz do OpenJK, com build-linux configurado):
    python3 resolve-assets/github/gen_readme_images.py
Precisa de: numpy, pillow, opencv-python, pycairo e as fontes de
resolve-assets/fonts/src instaladas no sistema (Rajdhani, Inter, JetBrains Mono).
"""
import os
import subprocess
import sys
import tempfile

import cairo
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "docs", "images")
ART = os.path.join(ROOT, "resolve-assets", "art")
sys.path.insert(0, ART)
import gen_splash_logo as SL  # noqa: E402  (mesmas cores, camadas e desfoque da abertura)

INK = SL.INK
CYAN = SL.CYAN
RED = SL.RED
WHITE = SL.WHITE
AMBER = (1.0, 0.69, 0.13)


def run(cmd, env=None):
	e = dict(os.environ)
	if env:
		e.update(env)
	subprocess.run(cmd, check=True, env=e, stdout=subprocess.DEVNULL)


# --------------------------------------------------------------------------
# marca: faixa e prévia social, recortadas da arte da abertura
# --------------------------------------------------------------------------
def brand():
	src = os.path.join(ART, "out", "splash_logo_preview.png")
	run([sys.executable, os.path.join(ART, "gen_splash_logo.py")])
	im = Image.open(src).convert("RGB")	# 1920x1080
	band = im.crop((0, 250, 1920, 935)).resize((1280, 457), Image.LANCZOS)
	band.save(os.path.join(OUT, "banner.png"), optimize=False)
	soc = im.resize((1280, 720), Image.LANCZOS).crop((0, 30, 1280, 670))
	soc.save(os.path.join(OUT, "social-preview-logo.png"))


# --------------------------------------------------------------------------
# fundo neutro para os menus (no jogo é a foto do mapa)
# --------------------------------------------------------------------------
def menu_background(path):
	W, H = 1920, 1080
	yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
	d = np.sqrt(((xx - W * 0.62) / (W * 0.7)) ** 2 + ((yy - H * 0.35) / (H * 0.8)) ** 2)
	img = np.zeros((H, W, 3), np.float32) + np.array([0.09, 0.12, 0.16], np.float32)
	img += (np.clip(1 - d, 0, 1) ** 1.6)[..., None] * np.array([0.10, 0.16, 0.22], np.float32)
	rng = np.random.default_rng(11)
	img += rng.normal(0, 0.008, (H, W, 1)).astype(np.float32)
	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
	c = cairo.Context(s)
	for _ in range(260):
		x, y = rng.uniform(0, W), rng.uniform(0, H)
		c.set_source_rgba(0.8, 0.9, 1.0, rng.uniform(0.15, 0.6))
		c.arc(x, y, rng.uniform(0.6, 1.6), 0, 6.2832)
		c.fill()
	stars, _ = SL.to_rgb(s)
	img += SL.blur(stars, 2) * 0.8 + stars * 0.6
	Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8), "RGB").save(path)


# --------------------------------------------------------------------------
# menus: mesmo caminho do tests/resolve/ui_previews.sh, com fundo neutro
# --------------------------------------------------------------------------
MENUS = [
	("menu_guns", "en", "resolve.menu", "resolve", ["guns_1", "-rs_rules", "rs_guns"], "rs_gunRunSpread=3;rs_gunPerfectMult=150"),
	# arquivo de saída, idioma, arquivo .menu, menu, foco e grupos
	("menu_main", "en", "main.menu", "main", ["nav_resolve"], "ui_rsPfMainKills=128;ui_rsPfMainDuels=34/52"),
	("menu_resolve", "en", "resolve.menu", "resolve", ["card_hardcore"]),
	("menu_hud", "en", "resolve.menu", "resolve", ["-", "-rs_rules", "rs_hud"]),
	("menu_servers", "en", "servers.menu", "joinserver", ["serverlist"]),
	("menu_saber", "en", "character.menu", "saberMenu", ["trail", "-saber", "-saber2"],
	 "ui_saber_color=purple;rs_trail=3;rs_trailTimeSharp=10;rs_styleMain=6;rs_pistolStyle=5;ui_rsStyleShow=3"),
	("menu_pistol", "en", "resolve.menu", "resolve", ["pistol_4", "-rs_rules", "rs_pistol"], "rs_styleMain=6;rs_pistolStyle=5;rs_pistolPose=1;rs_pistolCam=0"),
	("menu_saber_rgb", "en", "character.menu", "saberMenu", ["greenicon", "-saber", "-saber2"],
	 "ui_saber_type=dual;ui_saber_color=rgb;ui_saber2_color=rgb;ui_rsRgbShow=d12;ui_rsR2=255;ui_rsG2=110;ui_rsB2=180"),
	("menu_duels", "en", "resolve.menu", "resolve", ["duel_1", "-rs_rules", "rs_duel"], "rs_duelGlow=1;rs_duelCalm=5000;rs_duelDistance=1024"),
	("menu_combat", "en", "resolve.menu", "resolve", ["combat_8", "-rs_rules", "rs_combat"]),
	("menu_guard", "en", "resolve.menu", "resolve", ["feel_1", "-rs_rules", "rs_feel"]),
	("menu_effects", "en", "resolve.menu", "resolve", ["fx_8", "-rs_rules", "rs_fx"]),
	("menu_keys", "en", "settings.menu", "controlsMenu", ["rs_defaultkeys", "-keys_move", "keys_resolve"]),
]


def menus(tmp, bg):
	P = os.path.join(ROOT, "resolve-assets", "pk3")
	M = os.path.join(P, "ui", "rs")
	inc = ["-I" + os.path.join(ROOT, d) for d in ("codemp", "shared", "build-linux/shared", "codemp/ui")]
	ub = os.path.join(tmp, "rs_ui_preview")
	run(["gcc", "-std=gnu99", "-w", "-O1", '-DARCH_STRING="x86_64"', '-DRS_BUILD=""', "-DUI_BUILD"] + inc + ["-o", ub,
		os.path.join(ROOT, "tests/resolve/rs_ui_preview.c"), os.path.join(ROOT, "codemp/ui/ui_shared.c"),
		os.path.join(ROOT, "codemp/ui/ui_rs.c"), os.path.join(ROOT, "shared/qcommon/q_string.c"),
		os.path.join(ROOT, "codemp/qcommon/q_shared.c"), os.path.join(ROOT, "shared/qcommon/q_math.c"),
		os.path.join(ROOT, "shared/qcommon/q_color.c"), "-lm", "-Wl,--unresolved-symbols=ignore-all"])
	pv = os.path.join(ROOT, "tests/resolve/ui_preview.py")
	for name, lang, f, menu, rest, *cv in MENUS:
		dump = os.path.join(tmp, name + ".dump")
		png = os.path.join(tmp, name + ".png")
		run([ub, P, dump, "1920", "1080", lang, os.path.join(M, f), menu] + rest, {"RS_CVARS": cv[0]} if cv else {})
		run([sys.executable, pv, P, dump, png, "1920", "1080", bg])
		Image.open(png).convert("RGB").save(os.path.join(OUT, name + ".jpg"), quality=90, subsampling=0)

	# carregamento do mapa e placar (cgame)
	cinc = ["-I" + os.path.join(ROOT, d) for d in ("codemp", "shared", "build-linux/shared", "codemp/cgame")]
	lb = os.path.join(tmp, "rs_load_preview")
	run(["gcc", "-std=gnu99", "-w", "-O1", '-DARCH_STRING="x86_64"', "-D_CGAME"] + cinc + ["-o", lb,
		os.path.join(ROOT, "tests/resolve/rs_load_preview.c"), os.path.join(ROOT, "codemp/cgame/cg_resolve_load.c"),
		os.path.join(ROOT, "shared/qcommon/q_string.c"), os.path.join(ROOT, "codemp/qcommon/q_shared.c"),
		os.path.join(ROOT, "shared/qcommon/q_math.c"), os.path.join(ROOT, "shared/qcommon/q_color.c"),
		"-lm", "-Wl,--unresolved-symbols=ignore-all"])
	for name, env, extra in (("menu_loading", {}, ["7"]), ("menu_scoreboard", {"RS_SCORE": "team"}, [])):
		dump = os.path.join(tmp, name + ".dump")
		png = os.path.join(tmp, name + ".png")
		run([lb, P, dump, "1920", "1080", "en"] + extra, env)
		run([sys.executable, pv, P, dump, png, "1920", "1080", bg])
		Image.open(png).convert("RGB").save(os.path.join(OUT, name + ".jpg"), quality=90, subsampling=0)


# --------------------------------------------------------------------------
# HUD: o que o teste da HUD desenhou, com as fontes do mod
# --------------------------------------------------------------------------
def hud_scenes(path):
	scenes, cur = [], None
	for line in open(path, encoding="utf-8", errors="replace"):
		line = line.rstrip("\n")
		if line.startswith("SCENE"):
			cur = {"title": line[6:], "frame": [], "w": 1920, "h": 1080}
			scenes.append(cur)
		elif line.startswith("FRAME"):
			cur["frame"] = []
		elif line.startswith("SCREEN"):
			_, w, h = line.split()
			cur["w"], cur["h"] = int(w), int(h)
		elif line[:2] in ("R ", "T ") and cur is not None:
			cur["frame"].append(line)
	return scenes


def font_kind(text):
	digits = True
	for ch in text:
		if "a" <= ch <= "z":
			return 2
		if "A" <= ch <= "Z":
			digits = False
	return 1 if digits else 0


def draw_hud(scene, w, h):
	"""Desenha a cena. Os textos do meio da tela (etiqueta e detalhe) são
	centralizados de novo, porque o teste mede com a largura da fonte falsa."""
	s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
	c = cairo.Context(s)
	sx, sy = w / 640.0, h / 480.0
	for line in scene["frame"]:
		p = line.split(" ", 9)
		if p[0] == "R":
			x, y, ww, hh, r, g, b, a = map(float, p[1:9])
			c.set_source_rgba(r, g, b, a)
			c.set_antialias(cairo.ANTIALIAS_NONE)
			c.rectangle(x * sx, y * sy, ww * sx, hh * sy)
			c.fill()
			c.set_antialias(cairo.ANTIALIAS_DEFAULT)
		else:
			x, y, sc, r, g, b, a = map(float, p[1:8])
			text = p[9] if len(p) > 9 else ""
			k = font_kind(text)
			face, em, track = (("Rajdhani", 22.2, 0.08), ("JetBrains Mono", 16.5, 0.0), ("Inter", 16.0, 0.0))[k]
			size = em * sc * sy
			c.select_font_face(face, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if k == 0 else cairo.FONT_WEIGHT_NORMAL)
			c.set_font_size(size)
			widths = [c.text_extents(ch).x_advance + track * size for ch in text]
			tw = sum(widths)
			px = x * sx
			if 600 < px < 1320 and 560 < y * sy < 700:
				px = w / 2 - tw / 2
			base = y * sy + 13.3 * sc * sy
			for dx, dy, col in ((1.5, 1.5, (0, 0, 0, a * 0.7)), (0, 0, (r, g, b, a))):
				c.set_source_rgba(*col)
				cx = px + dx
				for ch, wd in zip(text, widths):
					c.move_to(cx, base + dy)
					c.show_text(ch)
					cx += wd
	return s


def hud(tmp):
	dump = os.path.join(tmp, "hud.dump")
	run([os.path.join(tempfile.gettempdir(), "resolve-tests", "rs_hud_test")], {"RS_HUD_DUMP": dump, "RS_HUD_LANG": "en"})
	sc = hud_scenes(dump)
	W, H = 1600, 520
	out = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H)
	c = cairo.Context(out)
	g = cairo.LinearGradient(0, 0, 0, H)
	g.add_color_stop_rgb(0, 0.075, 0.095, 0.125)
	g.add_color_stop_rgb(1, 0.04, 0.05, 0.07)
	c.set_source(g)
	c.rectangle(0, 0, W, H)
	c.fill()
	cache = {}

	def panel(idx, crop, dst, scale, caption):
		if idx not in cache:
			cache[idx] = draw_hud(sc[idx], sc[idx]["w"], sc[idx]["h"])
		x0, y0, cw, ch = crop
		c.save()
		c.translate(dst[0], dst[1])
		c.rectangle(0, 0, cw * scale, ch * scale)
		c.clip()
		c.scale(scale, scale)
		c.set_source_surface(cache[idx], -x0, -y0)
		c.paint()
		c.restore()
		yy = dst[1] + ch * scale + 18
		c.set_source_rgba(1, 1, 1, 0.09)
		c.rectangle(dst[0], yy, cw * scale, 1)
		c.fill()
		c.select_font_face("Rajdhani", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
		c.set_font_size(17)
		c.set_source_rgba(*CYAN, 0.9)
		x = dst[0]
		for ch_ in caption.upper():
			c.move_to(x, yy + 26)
			c.show_text(ch_)
			x += c.text_extents(ch_).x_advance + 1.6

	# cenas do teste: 0 HUD completa, 1 barra central, 2 postura quebrada, 4 estilo 2 com perfeito
	panel(4, (760, 470, 400, 210), (60, 36), 1.0, "Perfect block: counter ring, quick attack armed")
	panel(0, (760, 470, 400, 210), (600, 36), 1.0, "Block result and guard time")
	panel(2, (720, 590, 480, 90), (1140, 96), 0.85, "Posture broken")
	panel(0, (30, 955, 600, 100), (60, 352), 1.0, "Posture, health and Force (full HUD)")
	panel(1, (690, 960, 540, 60), (760, 372), 1.25, "Center posture bar")
	out.write_to_png(os.path.join(OUT, "hud.png"))


# --------------------------------------------------------------------------
# diagrama: tempo de guarda no momento do golpe
# --------------------------------------------------------------------------
def timing():
	W, H = 1600, 430
	s = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H)
	c = cairo.Context(s)
	c.set_source_rgb(*INK)
	c.paint()

	def text(x, y, t, size, col, face="Rajdhani", bold=True, align=0, track=0.06):
		c.select_font_face(face, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
		c.set_font_size(size)
		widths = [c.text_extents(ch).x_advance + track * size for ch in t]
		tw = sum(widths) - (track * size if t else 0)
		x -= tw * align / 2.0
		c.set_source_rgba(*col)
		for ch, wd in zip(t, widths):
			c.move_to(x, y)
			c.show_text(ch)
			x += wd

	x0, x1, y = 120, 1480, 220
	# escala: 0–150 ms esticado (o perfeito precisa aparecer), 150–3000 comprimido
	def X(ms):
		if ms <= 150:
			return x0 + ms / 150.0 * 300
		return x0 + 300 + (min(ms, 3400) - 150) / 3250.0 * (x1 - x0 - 300)

	zones = [(0, 150, WHITE, "PERFECT", "no damage · attacker +20 posture"),
			 (150, 2000, CYAN, "BLOCK", "no damage · your posture +15"),
			 (2000, 3400, RED, "POOR", "half damage · your posture +40")]
	for a, b, col, name, sub in zones:
		xa, xb = X(a), X(b)
		c.set_source_rgba(*col, 0.16)
		c.rectangle(xa, y - 34, xb - xa - 4, 68)
		c.fill()
		c.set_source_rgba(*col, 1)
		c.rectangle(xa, y + 30, xb - xa - 4, 4)
		c.fill()
		text((xa + xb) / 2, y + 8, name, 30, (*col, 1), align=1, track=0.14)
		text((xa + xb) / 2, y + 78, sub, 17, (1, 1, 1, 0.62), face="Inter", bold=False, align=1, track=0)
	# guarda pesada: o normal vai até 3 s
	xa, xb = X(2000), X(3000)
	c.set_source_rgba(*CYAN, 0.55)
	for xx in range(int(xa), int(xb), 14):
		c.rectangle(xx, y - 52, 7, 3)
		c.fill()
	text((xa + xb) / 2, y - 62, "HEAVY GUARD: BLOCK UP TO 3 S", 15, (*CYAN, 0.85), align=1)
	# marcas
	for ms, lab in ((0, "0"), (150, "150 ms"), (2000, "2 s"), (3000, "3 s")):
		xx = X(ms)
		c.set_source_rgba(1, 1, 1, 0.35)
		c.rectangle(xx - 1, y + 40, 2, 14)
		c.fill()
		text(xx, y + 120, lab, 16, (1, 1, 1, 0.5), face="JetBrains Mono", bold=False, align=1, track=0)
	text(x0, 70, "HOW LONG YOUR GUARD WAS UP WHEN THE HIT LANDED", 26, (1, 1, 1, 0.92), track=0.1)
	text(x0, 104, "Press block just before the hit. Releasing and pressing again within 0.4 s never gives a perfect.",
		 18, (1, 1, 1, 0.55), face="Inter", bold=False, track=0)
	s.write_to_png(os.path.join(OUT, "timing.png"))


# --------------------------------------------------------------------------
# rastro: o código do jogo (cg_resolve_trail.c) num golpe de mentira
# --------------------------------------------------------------------------
def trail(tmp):
	import struct
	inc = ["-I" + os.path.join(ROOT, d) for d in ("codemp", "shared", "build-linux/shared", "codemp/cgame")]
	tb, raw, ppm = (os.path.join(tmp, n) for n in ("rs_trail_test", "tex.raw", "o.ppm"))
	run(["gcc", "-std=gnu99", "-w", "-O2", '-DARCH_STRING="x86_64"', "-D_CGAME"] + inc + ["-o", tb,
		os.path.join(ROOT, "tests/resolve/rs_trail_test.c"), os.path.join(ROOT, "codemp/cgame/cg_resolve_trail.c"),
		os.path.join(ROOT, "shared/qcommon/q_string.c"), os.path.join(ROOT, "codemp/qcommon/q_shared.c"),
		os.path.join(ROOT, "shared/qcommon/q_math.c"), os.path.join(ROOT, "shared/qcommon/q_color.c"),
		"-lm", "-Wl,--unresolved-symbols=ignore-all"])
	with open(raw, "wb") as f:
		for n in ("saber_glow", "saber_core", "saber_edge", "saber_edgecore"):
			im = Image.open(os.path.join(ROOT, "resolve-assets/pk3/gfx/rs", n + ".png")).convert("RGBA")
			f.write(struct.pack("<ii", *im.size) + im.tobytes())
	W, H = 400, 330
	out = Image.new("RGB", (W * 4, H))
	d = ImageDraw.Draw(out)
	font = ImageFont.truetype(os.path.join(ROOT, "resolve-assets/fonts/src/inter-latin-600-normal.ttf"), 22)
	blue, custom = ("0.10", "0.32", "1"), ("0", "1", "0.78")
	for i, (label, rgb, st) in enumerate((("Resolve", blue, 2), ("Precise", blue, 3), ("Resolve, RGB", custom, 2), ("Precise, RGB", custom, 3))):
		run([tb, raw, ppm, "125", *rgb, "105", str(st)])
		out.paste(Image.open(ppm).crop((130, 80, 130 + W, 80 + H)), (i * W, 0))
		d.text((i * W + 20, H - 46), label, fill=(200, 208, 216), font=font)
	out.save(os.path.join(OUT, "trail.jpg"), quality=92, subsampling=0)


def main():
	os.makedirs(OUT, exist_ok=True)
	with tempfile.TemporaryDirectory() as tmp:
		brand()
		timing()
		bg = os.path.join(tmp, "bg.png")
		menu_background(bg)
		menus(tmp, bg)
		hud(tmp)
		trail(tmp)
	for f in sorted(os.listdir(OUT)):
		print(f, os.path.getsize(os.path.join(OUT, f)) // 1024, "KB")


if __name__ == "__main__":
	main()
