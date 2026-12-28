"""
RESOLVE — imagens do repositório (README do GitHub)

Gera em docs/images/:
  banner.png            faixa com a marca, para o topo do README
  social-preview-logo.png 1280x640, versão só com a marca (a principal, social-preview.png, vem do make_trailer.py)
  timing.png            diagrama da janela do bloqueio
  hud.jpg               a HUD num bloqueio perfeito, sobre uma foto do jogo
  menu_*.jpg            menus desenhados pelo código de verdade dos menus (fora do jogo)
  trail.jpg             os dois rastros do sabre, desenhados pelo código do jogo (rs_trail_test)

Os menus e a HUD são desenhados fora do jogo pelos mesmos programas dos
testes (tests/resolve). O fundo dos menus, no jogo, é a foto do mapa; aqui
entra uma foto do Photo mode que já está em docs/images.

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
# menus: mesmo caminho do tests/resolve/ui_previews.sh; no lugar das fotos dos mapas, uma foto do Photo mode
# --------------------------------------------------------------------------
# menu do servidor: gente inventada, no formato que o servidor manda (rs_admin.c, RS_AdmSendLists)
SERVER = ("ui_rsLevel=3;ui_rsLogged=1;ui_rsAccount=Bruno;ui_rsConn=1;ui_rsTime=1d;ui_rsReason=runs from every duel;"
	"ui_rsList_p=" + "".join("\t".join(map(str, r)) + "\n" for r in ((0, 3, 0, 0, 0), (1, 0, 5, 0, 0), (2, 2, 0, 0, 0), (3, 0, 0, 0, 1), (4, 0, 0, 0, 1), (5, 1, 0, 0, 0), (6, 0, 4, 1, 0), (7, 0, 8, 0, 0)))
	+ ";ui_rsList_c=" + "".join("\t".join(map(str, r)) + "\n" for r in (("Bruno", 3, 0, 1), ("Kael", 2, 40, 1), ("Yan", 1, 7300, 0), ("Rosh", 1, 900000, 0))))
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
	("menu_profile", "en", "ingame_char.menu", "ingame_profile", ["who_0"], "ui_rsPfWho=0;ui_rsPfKills=128;ui_rsPfDuels=34/52;ui_rsPfPerfect=342;ui_rsPfStreak=9;ui_rsPfDeaths=74;ui_rsPfKD=1.73;"
	 "ui_rsPfDecisive=31;ui_rsPfShots=26;ui_rsPfWon=34;ui_rsPfTotal=52;ui_rsPfDuelStreak=5;ui_rsPfClean=2;ui_rsPfPerfectRate=23%;ui_rsPfDuelsRate=65%"),
	("menu_ingame", "en", "ingame.menu", "ingame", ["resolve"]),
	("menu_saber_rgb", "en", "character.menu", "saberMenu", ["greenicon", "-saber", "-saber2"],
	 "ui_saber_type=dual;ui_saber_color=rgb;ui_saber2_color=rgb;ui_rsRgbShow=d12;ui_rsR2=255;ui_rsG2=110;ui_rsB2=180"),
	("menu_duels", "en", "resolve.menu", "resolve", ["duel_1", "-rs_rules", "rs_duel"], "rs_duelGlow=1;rs_duelCalm=5000;rs_duelDistance=1024"),
	("menu_combat", "en", "resolve.menu", "resolve", ["combat_8", "-rs_rules", "rs_combat"]),
	("menu_guard", "en", "resolve.menu", "resolve", ["feel_1", "-rs_rules", "rs_feel"]),
	("menu_effects", "en", "resolve.menu", "resolve", ["fx_8", "-rs_rules", "rs_fx"]),
	("menu_server", "en", "server.menu", "rsserver", ["sv_players_noduel", "sv_players"], SERVER),
	("menu_server_accounts", "en", "server.menu", "rsserver", ["sv_accs_aadm", "sv_accs"], SERVER),
	("menu_keys", "en", "settings.menu", "controlsMenu", ["rs_defaultkeys", "-keys_move", "keys_resolve"]),
]

# dentro do jogo a partida fica à vista: entra uma foto inteira atrás
BEHIND = {"menu_ingame": "photo_guard.jpg", "menu_server": "photo_block.jpg", "menu_server_accounts": "photo_block.jpg", "menu_profile": "photo_holdout.jpg"}


def view(dump, out, extra, bg=None):
	run([sys.executable, os.path.join(ROOT, "tests/resolve/draw_view.py"), dump, out] + ([bg] if bg else []), {"RS_PK3": os.path.join(ROOT, "resolve-assets", "pk3"), "RS_EXTRA": extra})


def photo(name, w, h, y=0.5):
	"""foto do repositório cortada na proporção pedida"""
	im = Image.open(os.path.join(OUT, name)).convert("RGB")
	iw, ih = im.size
	im = im.crop((0, 0, round(iw * 0.93), round(ih * 0.93)))	# sem a marca do canto
	iw, ih = im.size
	cw, ch = min(iw, ih * w / h), min(ih, iw * h / w)
	x0, y0 = (iw - cw) / 2, (ih - ch) * y
	return im.crop((round(x0), round(y0), round(x0 + cw), round(y0 + ch))).resize((w, h), Image.LANCZOS)


def sources(*names):
	return [os.path.join(ROOT, n) for n in names] + [os.path.join(ROOT, n) for n in ("codemp/ui/rs_draw.c", "codemp/game/bg_misc.c", "codemp/game/rs_text.c",
		"shared/qcommon/q_string.c", "codemp/qcommon/q_shared.c", "shared/qcommon/q_math.c", "shared/qcommon/q_color.c")]


def menus(tmp):
	P = os.path.join(ROOT, "resolve-assets", "pk3")
	M = os.path.join(P, "ui", "rs")
	extra = os.path.join(tmp, "extra")
	os.makedirs(os.path.join(extra, "levelshots", "mp"))
	photo("photo_window.jpg", 512, 512).save(os.path.join(extra, "levelshots", "mp", "ffa3.jpg"), quality=92)
	for m in ("ffa1", "ffa2", "ffa4", "ffa5"):	# o fundo começa numa foto qualquer
		photo("photo_window.jpg", 512, 512).save(os.path.join(extra, "levelshots", "mp", m + ".jpg"), quality=92)
	inc = ["-I" + os.path.join(ROOT, d) for d in ("codemp", "shared", "build-linux/shared", "codemp/ui")]
	ub = os.path.join(tmp, "rs_ui_preview")
	run(["gcc", "-std=gnu99", "-w", "-O1", '-DARCH_STRING="x86_64"', '-DRS_BUILD=""', "-DUI_BUILD", "-DRSD_TEST"] + inc + ["-o", ub]
		+ sources("tests/resolve/rs_ui_preview.c", "codemp/ui/ui_shared.c", "codemp/ui/ui_rs.c", "codemp/ui/ui_rs_paint.c", "codemp/ui/ui_rs_server.c", "codemp/game/rs_admin_text.c") + ["-lm", "-Wl,--unresolved-symbols=ignore-all"])
	for name, lang, f, menu, rest, *cv in MENUS:
		dump = os.path.join(tmp, name + ".dump")
		run([ub, P, dump, "1920", "1080", lang, os.path.join(M, f), menu] + rest, {"RS_CVARS": cv[0]} if cv else {})
		bg = os.path.join(tmp, "bg.png")
		if name in BEHIND:
			photo(BEHIND[name], 1920, 1080).save(bg)
		view(dump, tmp, extra, bg if name in BEHIND else None)
		Image.open(os.path.join(tmp, name + ".png")).convert("RGB").save(os.path.join(OUT, name + ".jpg"), quality=90, subsampling=0)
	return extra


# --------------------------------------------------------------------------
# HUD, placar e carregamento: o que o teste da HUD desenhou, sobre fotos do jogo
# --------------------------------------------------------------------------
def hud(tmp, extra):
	inc = ["-I" + os.path.join(ROOT, d) for d in ("codemp", "shared", "build-linux/shared", ".", "codemp/cgame")]
	cg = ["codemp/cgame/cg_resolve%s.c" % n for n in ("_hud", "_feel", "_profile", "_crosshair", "_screen", "_vehicle", "_duel", "_load")]
	hb, dump, out = os.path.join(tmp, "rs_hud_test"), os.path.join(tmp, "hud.dump"), os.path.join(tmp, "hud")
	run(["gcc", "-std=gnu99", "-w", "-O1", '-DARCH_STRING="x86_64"', "-D_CGAME", "-DRSD_TEST"] + inc + ["-o", hb]
		+ sources("tests/resolve/rs_hud_test.c", *cg, "codemp/game/rs_shared.c", "codemp/game/bg_weapons.c") + ["-lm", "-Wl,--unresolved-symbols=ignore-all"])
	run([hb], {"RS_HUD_DUMP": dump, "RS_HUD_LANG": "en", "RS_PK3": os.path.join(ROOT, "resolve-assets", "pk3")})
	bg = os.path.join(tmp, "bg.png")
	for scene, name, pic in (("02_perfeito", "hud.jpg", "photo_block.jpg"), ("41_placar_equipes", "menu_scoreboard.jpg", "photo_duel_white.jpg"), ("42_carregando", "menu_loading.jpg", None)):
		if pic:
			photo(pic, 1920, 1080).save(bg)
		view(dump, out, extra, bg if pic else None)
		Image.open(os.path.join(out, scene + ".png")).convert("RGB").save(os.path.join(OUT, name), quality=90, subsampling=0)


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
			 (2000, 3400, RED, "POOR", "25% damage · your posture +40")]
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
	text((xa + xb) / 2, y - 62, "HEAVY GUARD: BLOCK UP TO 3 S, THEN 12.5% DAMAGE", 15, (*CYAN, 0.85), align=1)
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
		hud(tmp, menus(tmp))
		trail(tmp)
	for f in sorted(os.listdir(OUT)):
		print(f, os.path.getsize(os.path.join(OUT, f)) // 1024, "KB")


if __name__ == "__main__":
	main()
