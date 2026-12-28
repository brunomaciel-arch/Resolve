#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: gera os menus da interface nova (ui/rs/*.menu), as listas de menus e os textos
em inglês e português (ui/rs/strings.txt).

Os menus só dizem onde fica cada coisa e o que ela faz; o desenho é do código
(codemp/ui/ui_rs_paint.c, palavra-chave rsStyle). Medidas em 1920x1080: o jogo converte ao
carregar, e a tela inteira cabe em qualquer proporção sem esticar.

Uso: python3 resolve-assets/gen_ui.py
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "pk3", "ui", "rs")

# ------------------------------------------------------------------ constantes do jogo
T_TEXT, T_BUTTON, T_EDIT, T_LISTBOX, T_SLIDER, T_YESNO, T_MULTI, T_BIND = 0, 1, 4, 6, 10, 11, 12, 13
T_OWNERDRAW = 8
# componentes (codemp/ui/ui_rs.h)
NAV, TAB, ROW, PRIMARY, GHOST, SECTION, TEXT, PANEL, LINE, DIAMOND, EMBLEM, BG, HINTS, CAT = range(1, 15)
CARD, SEGMENT, DETAIL, CAPTION, SCRIM, KV, WORDMARK, PLAYERCARD, SERVERINFO, TITLE = range(16, 26)
LIST, COLHEAD, BROWSERINFO, STATUS, IMAGELIST, SWATCH, MAPCARD, CHOICE, DROP, VOTE, FIELD, SIEGEGOALS, SIEGEMAP = range(26, 39)
STYLE_NAMES = {1: "NAV", 2: "TAB", 3: "ROW", 4: "PRIMARY", 5: "GHOST", 6: "SECTION", 7: "TEXT", 8: "PANEL", 9: "LINE",
			   10: "DIAMOND", 11: "EMBLEM", 12: "BG", 13: "HINTS", 14: "CAT", 16: "CARD", 17: "SEGMENT", 18: "DETAIL",
			   19: "CAPTION", 20: "SCRIM", 21: "KV", 22: "WORDMARK", 23: "PLAYERCARD", 24: "SERVERINFO", 25: "TITLE",
			   26: "LIST", 27: "COLHEAD", 28: "BROWSERINFO", 29: "STATUS", 30: "IMAGELIST", 31: "SWATCH", 32: "MAPCARD",
			   33: "CHOICE", 34: "DROP", 35: "VOTE", 36: "FIELD", 37: "SIEGEGOALS", 38: "SIEGEMAP"}
F_DISP, F_DISPB, F_TEXT, F_TEXTB, F_MONO, F_CAPS = 5, 6, 7, 8, 9, 10
SND = 'play "sound/interface/button1.wav"'
AMBER = "1 0.69 0.125 1"
RED = "1 0.231 0.306 1"

# ------------------------------------------------------------------ textos
S = {}


def tr(key, en, pt):
	"""registra um texto e devolve a referência @RS_..."""
	key = "RS_" + key
	if key in S and S[key] != (en, pt):
		raise SystemExit("texto repetido com valores diferentes: " + key)
	S[key] = (en, pt)
	return "@" + key


# textos usados pelo código (ui_rs_paint.c)
tr("OFF", "Off", "Desligado")
tr("KEYS", "Keys", "Teclas")
tr("YES", "Yes", "Sim")
tr("NO", "No", "Não")
tr("TAGLINE", "Timed saber combat", "Combate de sabre por tempo")
tr("DETAIL_EMPTY", "Point at an option to see what it does.", "Aponte para uma opção para ver o que ela faz.")
tr("SI_RULES", "Rules of this server", "Regras deste servidor")
tr("SI_PERFECT", "Perfect block", "Bloqueio perfeito")
tr("SI_NORMAL", "Normal block up to", "Bloqueio normal até")
tr("SI_DECAY", "Posture recovery", "Recuperação da Postura")
tr("SI_BREAK", "Broken guard", "Postura quebrada")
tr("HINTS_INGAME_SV", "UP DOWN:choose|Enter:select|Esc:back", "UP DOWN:escolher|Enter:selecionar|Esc:voltar")
tr("SV_ONLYOWNER", "On this server, only the owner changes this rule.", "Neste servidor, só o dono muda esta regra.")
tr("SV_HIDDEN", "Hidden", "Oculto")
tr("SI_HIDDEN", "The owner keeps the rules of this server hidden.", "O dono não mostra as regras deste servidor.")
tr("SV_NOW", "Just now", "Agora há pouco")
tr("SV_AGO", "%s ago", "Há %s")
tr("SV_ONLINE", "Online now", "Online agora")
tr("SV_BLOCKED", "blocked for you", "bloqueado para você")
tr("SV_NOMOD", "no mod", "sem o mod")
tr("SV_P_BAN", "banned", "banido")
tr("SV_P_MUTE", "muted", "sem chat")
tr("SV_P_FREEZE", "frozen", "congelado")
tr("SV_P_DUEL", "no duels", "sem duelos")
tr("SV_P_GOD", "invincible", "invencível")
tr("SV_P_VAN", "invisible", "invisível")
tr("SI_OFF", "This server is not running Resolve.", "Este servidor não usa o Resolve.")
# telas de carregamento (ui_rs_paint.c: conexão; cg_resolve_load.c usa a mesma lista de dicas)
tr("LD_STARTING", "Starting", "Iniciando")
tr("LD_CONNECTING", "Connecting", "Conectando")
tr("LD_LOCAL", "Local game", "Partida local")
tr("LD_AWAIT_CONN", "Waiting for the server", "Esperando o servidor")
tr("LD_AWAIT_CHAL", "Waiting for the challenge", "Esperando o desafio")
tr("LD_GAMESTATE", "Receiving the game state", "Recebendo o estado da partida")
tr("LD_ATTEMPT", "attempt %i", "tentativa %i")
tr("LD_TIP", "Tip", "Dica")
tr("LD_ESC", "Cancel", "Cancelar")
tr("LD_LOADING", "Loading", "Carregando")
tr("LD_SABERONLY", "Sabers only", "Só sabres")
tr("LD_NOFORCE", "No Force powers", "Sem poderes da Força")
for k, en, pt in (("FFA", "Free for all", "Todos contra todos"), ("HOLOCRON", "Holocron", "Holocron"), ("JEDIMASTER", "Jedi Master", "Mestre Jedi"),
				  ("DUEL", "Duel", "Duelo"), ("POWERDUEL", "Power duel", "Duelo de poder"), ("SINGLE", "Single player", "Um jogador"),
				  ("TEAM", "Team FFA", "Equipes"), ("SIEGE", "Siege", "Cerco"), ("CTF", "Capture the flag", "Capture a bandeira"),
				  ("CTY", "Capture the Ysalamiri", "Capture o Ysalamiri")):
	tr("GT_" + k, en, pt)
for i, (en, pt) in enumerate((("Uninitiated", "Não iniciado"), ("Initiate", "Iniciado"), ("Padawan", "Padawan"), ("Jedi", "Jedi"),
							   ("Jedi Adept", "Jedi Adepto"), ("Jedi Guardian", "Jedi Guardião"), ("Jedi Knight", "Cavaleiro Jedi"),
							   ("Jedi Master", "Mestre Jedi"))):
	tr("FM_%d" % i, en, pt)
TIPS = [
	("Hold block just before the hit lands: within 150 ms it is a PERFECT block.",
	 "Segure o bloqueio logo antes do golpe chegar: até 150 ms é um bloqueio PERFEITO."),
	("Only the defender's Posture fills. Attacking is free; being blocked perfectly is not.",
	 "Só a Postura de quem defende enche. Atacar é de graça; levar um perfeito, não."),
	("Holding the guard too long turns it BAD: a quarter of the damage gets through.",
	 "Segurar a guarda tempo demais vira RUIM: um quarto do dano passa."),
	("A full Posture bar breaks your guard for 1.5 seconds. The next hit is a DECISIVE BLOW.",
	 "Barra de Postura cheia quebra a guarda por 1,5 segundo. O próximo golpe é DECISIVO."),
	("After a PERFECT block you have 0.6 s to counter for 25% more damage.",
	 "Depois de um PERFEITO você tem 0,6 s para contra-atacar com 25% a mais."),
	("Quick attack: in guard, press and hold attack, then let go of block. The swing skips its wind-up.",
	 "Ataque rápido: na guarda, segure o ataque e solte o bloqueio. O golpe sai sem preparação."),
	("Walking in guard with the walk key is a HEAVY guard: blocks cost half the Posture.",
	 "Andar na guarda com a tecla de andar é GUARDA PESADA: os bloqueios custam metade da Postura."),
	("Swingblock: hold block during your swing and the guard comes up the moment it ends. Not in the air.",
	 "Swingblock: segure o bloqueio no seu golpe e a guarda sobe assim que ele acaba. No ar não vale."),
	("Special moves go through any guard, but leave the attacker open for a second. Punish them.",
	 "Golpes especiais passam pela guarda, mas deixam quem usou aberto por 1 segundo. Puna."),
	("Feint: press the saber key before the blade lands to cancel it. Each one in a row costs more Posture.",
	 "Finta: aperte a tecla do sabre antes de a lâmina chegar para cancelar. Cada uma seguida custa mais Postura."),
	("A PERFECT block against someone above 80 Posture tears the saber out of their hands.",
	 "Um PERFEITO contra quem está acima de 80 de Postura arranca o sabre da mão dele."),
	("Press F7 (or /rs_menu) anytime for keys, HUD, rule presets and bot difficulty.",
	 "Aperte F7 (ou /rs_menu) a qualquer hora: teclas, HUD, presets de regras e bots."),
	("Your guard covers 240 degrees in front. Hits from behind always land.",
	 "A guarda cobre 240 graus à frente. Golpes pelas costas sempre acertam."),
	("F8 opens Photo mode. In demos and against bots: P plays and pauses, V records a video, click takes a photo.",
	 "F8 abre o Photo mode. Em demos e contra bots: P toca e pausa, V grava um vídeo, clique tira foto."),
	("After a PERFECT block, choose: strike for more damage, or KICK to add Posture and knock them down.",
	 "Depois de um PERFEITO, escolha: golpear tira mais vida; CHUTAR soma Postura e derruba."),
	("Swinging the same way again and again presses less and less. Change direction.",
	 "Golpear sempre para o mesmo lado pressiona cada vez menos. Mude a direção."),
	("Blocked a blow? Let go and press again right away: a fresh guard, perfect included.",
	 "Defendeu um golpe? Solte e aperte de novo na hora: guarda nova, com direito ao perfeito."),
	("Tapping block at nothing does not renew the guard: its time goes on, with no perfect.",
	 "Tocar o bloqueio à toa não renova a guarda: o tempo dela continua, sem perfeito."),
	("Knocked down by a kick? Any direction rolls you away before the next blow lands.",
	 "Caiu por um chute? Qualquer direção faz você sair rolando antes do próximo golpe."),
]
for i, (en, pt) in enumerate(TIPS):
	tr("TIP_%d" % (i + 1), en, pt)

# ------------------------------------------------------------------ medidas de texto (para larguras fixas)
_fonts = {}


def text_w(text, font, em, track=0.0):
	"""largura do texto, pela fonte real"""
	from PIL import ImageFont
	path = os.path.join(HERE, "fonts", "src", font)
	if path not in _fonts:
		_fonts[path] = ImageFont.truetype(path, 200)
	f = _fonts[path]
	return (f.getlength(text) + track * 200 * len(text)) * em / 200.0


def label_w(ref, font, em, track=0.0, upper=False):
	"""a maior largura entre inglês e português"""
	if ref.startswith("@"):
		texts = S[ref[1:]]
	else:
		texts = (ref,)
	return max(text_w(t.upper() if upper else t, font, em, track) for t in texts)


# ------------------------------------------------------------------ itens
ORDER = ["name", "group", "type", "rect", "rsStyle", "text", "font", "textscale", "textalign",
		 "forecolor", "cvar", "cvarFloat", "cvarFloatList", "cvarStrList", "maxChars", "maxPaintChars",
		 "rsSub", "rsSel", "rsGroupSel", "rsUnit", "rsColor", "rsFlow", "descText", "autowrapped", "cvarTest", "showCvar", "hideCvar",
		 "disableCvar", "enableCvar", "ownerdraw", "ownerdrawFlag", "feeder", "elementwidth", "elementheight", "elementtype",
		 "columns", "raw", "border", "decoration", "visible", "action", "doubleClick", "mouseEnter", "mouseExit"]


class Menu:
	def __init__(self, name, fullscreen=True, comment=""):
		self.name = name
		self.full = fullscreen
		self.comment = comment
		self.items = []
		self.props = []
		self.onOpen = []
		self.onClose = []
		self.onESC = []
		self.asset = None
		self.flow = 0

	def add(self, **kw):
		self.items.append(kw)
		return kw

	def emit(self):
		o = []
		if self.comment:
			o.append("// " + strip_accents(self.comment))
		o.append("menuDef")
		o.append("{")
		o.append('\tname\t\t\t"%s"' % self.name)
		o.append("\tfullScreen\t\t%d" % (1 if self.full else 0))
		o.append("\trect\t\t\t0 0 640 480")
		o.append("\tvisible\t\t\t0")
		o.append("\tfocusColor\t\t1 1 1 1")
		o.append("\tdisableColor\t0.5 0.5 0.5 1")
		o.append("\trsWide\t\t\t1\t\t// RESOLVE: desenhado para 1920x1080 (ui_rs.c)")
		for p in self.props:
			o.append("\t" + p)
		for ev, cmds in (("onOpen", self.onOpen), ("onClose", self.onClose), ("onESC", self.onESC)):
			if cmds:
				o.append("\t%s { %s }" % (ev, " ; ".join(cmds) + " ;"))
		for it in self.items:
			o.append(emit_item(it))
		o.append("}")
		return "\n".join(o)


def strip_accents(t):
	import unicodedata
	return unicodedata.normalize("NFKD", t).encode("ascii", "ignore").decode()


def q(s):
	if s is None:
		return '""'
	if s.startswith("@"):
		return s
	return '"%s"' % s.replace('"', "'")


def emit_item(kw):
	o = ["\titemDef", "\t{"]
	kw = dict(kw)
	style = kw.pop("style", 0)
	x, y, w, h = kw.pop("r")
	kw["rect"] = "%g %g %g %g" % (x, y, w, h)
	if style:
		kw["rsStyle"] = style
	kw.setdefault("visible", 1)
	if "type" not in kw:
		kw["type"] = T_TEXT
	for k in ORDER:
		if k not in kw:
			continue
		v = kw[k]
		if v is None or v is False:
			continue
		if k == "rsStyle":
			o.append("\t\trsStyle\t\t\t%d\t\t// %s" % (v, STYLE_NAMES[v]))
		elif k == "type":
			o.append("\t\ttype\t\t\t%d" % v)
		elif k in ("decoration", "autowrapped"):
			o.append("\t\t" + k)
		elif k in ("text", "descText", "rsSub", "cvar", "name", "group", "rsGroupSel", "rsUnit", "cvarTest"):
			o.append("\t\t%s\t\t%s" % (k, q(v)))
		elif k == "raw":	# linhas cruas (modelos 3D, cvarStrList feeder, horizontalscroll...)
			for line in v:
				o.append("\t\t" + line)
		elif k == "rsSel":
			o.append('\t\trsSel\t\t\t"%s=%s"' % v)	# um texto só: o leitor do jogo junta strings seguidas
		elif k == "cvarFloat":
			o.append('\t\tcvarFloat\t\t"%s" %g %g %g' % v)
		elif k == "cvarFloatList":
			o.append("\t\tcvarFloatList\t{ %s }" % " ".join("%s %g" % (q(a), b) for a, b in v))
		elif k == "cvarStrList":
			o.append("\t\tcvarStrList\t\t{ %s }" % " ".join("%s %s" % (q(a), q(b)) for a, b in v))
		elif k in ("showCvar", "hideCvar", "disableCvar", "enableCvar"):
			o.append("\t\t%s\t\t{ %s }" % (k, " ; ".join('"%s"' % x for x in v)))
		elif k in ("action", "mouseEnter", "mouseExit", "doubleClick"):
			o.append("\t\t%s { %s }" % (k, " ; ".join(v) + " ;"))
		else:
			o.append("\t\t%s\t\t\t%s" % (k, v))
	o.append("\t}")
	return "\n".join(o)


ASSETS = """\tassetGlobalDef
\t{
\t\tfont\t\t\t\t"ergoec" 18
\t\tsmallFont\t\t\t"ocr_a" 18
\t\tbigFont\t\t\t\t"anewhope" 20
\t\tsmall2Font\t\t\t"arialnb" 14
\t\tcursor\t\t\t\t"cursor"
\t\tgradientBar\t\t\t"ui/assets/gradientbar2.tga"
\t\titemFocusSound\t\t"sound/interface/menuroam.wav"
\t\tfadeClamp\t\t\t1.0
\t\tfadeCycle\t\t\t1
\t\tfadeAmount\t\t\t0.1
\t\tmoveRollSound\t\t"sound/player/roll1"
\t\tmoveJumpSound\t\t"sound/weapons/force/jump"
\t\tshadowColor\t\t\t0.1 0.1 0.1 0.25
\t\tprecacheSound
\t\t{
\t\t\t"sound/interface/choose_color.wav" ;
\t\t\t"sound/interface/choose_head.wav" ;
\t\t\t"sound/interface/choose_torso.wav" ;
\t\t\t"sound/interface/choose_saber.wav" ;
\t\t\t"sound/interface/choose_hilt.wav" ;
\t\t\t"sound/interface/choose_blade.wav" ;
\t\t\t"sound/interface/transition.wav" ;
\t\t\t"sound/interface/esc.wav" ;
\t\t\t"sound/interface/sub_select.wav" ;
\t\t}
\t}"""


def write_menu(fname, menus, assets=False):
	os.makedirs(OUT, exist_ok=True)
	body = ["// RESOLVE: gerado por resolve-assets/gen_ui.py - nao editar a mao.", "{"]
	if assets:
		body.append(ASSETS)
	for m in menus:
		body.append("\n".join("\t" + l for l in m.emit().split("\n")))
	body.append("}")
	text = "\n".join(body) + "\n"
	text.encode("ascii")
	with open(os.path.join(OUT, fname), "wb") as f:
		f.write(text.replace("\n", "\r\n").encode("ascii"))


# ------------------------------------------------------------------ medidas (1920x1080)
L, R = 96, 1824				# margens
CX, CW = 460, 880			# coluna do meio das telas com navegação
DX, DW = 1394, 430			# painel de detalhe
RH = 47						# altura de uma linha
INK = "0.949 0.965 0.98 "
CYAN = "0.247 0.878 1 1"
BLUE = "0.3 0.55 1 1"
GREY = "0.6 0.65 0.7 1"
ESC = 'play "sound/interface/esc.wav"'
YES_NO = [(tr("OFF", "Off", "Desligado"), 0), (tr("ON", "On", "Ligado"), 1)]


# ------------------------------------------------------------------ peças comuns
def background(m, live, kind=None):
	"""kind: None tela de trabalho; open menu sobre o cenário; model / modelleft lado do personagem livre; popup só escurece"""
	m.add(name="rs_bg", style=SCRIM if live else BG, r=(0, 0, 1920, 1080), rsSub=kind, decoration=True)


def hints(m, text, **kw):
	m.add(name="rs_hints", style=HINTS, r=(700, 995, 1124, 35), text=text, decoration=True, **kw)


def title(m, text, esc_cmds, sub=None, unit=None):
	m.add(name="rs_title", style=TITLE, type=T_BUTTON, r=(L, 62, 900, 56), text=text, descText=sub, rsUnit=unit, action=[SND] + esc_cmds)


def section(m, x, y, w, text, **kw):
	m.add(style=SECTION, r=(x, y, w, 18), text=text, decoration=True, **kw)


def text(m, x, y, w, h, ref, size=20, font=F_TEXT, color=INK + "0.84", **kw):
	kw.setdefault("decoration", True)
	m.add(style=TEXT, r=(x, y, w, h), text=ref, font=font, textscale=size / 10, forecolor=color, **kw)


def is_switch(lst):
	return lst is not None and len(lst) == 2 and sorted(v for _, v in lst) == [0, 1] and {k for k, _ in lst} == {"@RS_ON", "@RS_OFF"}


def rows(m, x, y, w, items, rh=RH, group=None, gap=26, prefix=None, flow=None):
	"""
	linhas de ajuste. Cada item: ("sec", texto), ("text", texto, altura), (tipo, rótulo, extras, descrição) ou um
	dict com kind. Se alguma linha depende do modo de jogo ou de outra opção, a coluna se fecha quando ela some
	(rsFlow, RS_UI_Flow); m.flow fica com o número da coluna. Devolve o y do fim, com tudo à mostra.
	"""
	kinds = {"yesno": T_YESNO, "multi": T_MULTI, "slider": T_SLIDER, "bind": T_BIND, "button": T_BUTTON, "edit": T_EDIT}
	g = dict(group=group, visible=0) if group else {}

	def cond(it):
		it = it[2] if isinstance(it, tuple) and len(it) == 4 else it
		return isinstance(it, dict) and ("showCvar" in it or "hideCvar" in it)
	if flow is None and any(cond(it) for it in items):
		m.flow = flow = m.flow + 1
		assert flow <= 7, m.name

	def fl(pitch):
		return dict(rsFlow="%d %g" % (flow, pitch)) if flow else {}
	first = True
	for i, it in enumerate(items):
		if isinstance(it, tuple) and it[0] == "sec" or isinstance(it, dict) and it.get("kind") == "sec":
			label = it[1] if isinstance(it, tuple) else it["text"]
			y += 0 if first else gap
			section(m, x, y, w, label, **fl(0), **g)
			y += 26
			first = False
			continue
		first = False
		if isinstance(it, tuple) and it[0] == "text":
			text(m, x + 20, y + 10, w - 40, it[2], it[1], size=18, color=INK + "0.72", autowrapped=True, **fl(0), **g)
			y += it[2] + 10
			continue
		if isinstance(it, tuple):
			t, label, extra, desc = it
			kw = dict(type=t, text=label, descText=desc, **extra)
		else:
			kw = dict(it)
			kind = kw.pop("kind", None)
			if kind:
				kw["type"] = kinds[kind]
		if kw["type"] == T_MULTI and is_switch(kw.get("cvarFloatList")):
			kw["type"] = T_YESNO
			del kw["cvarFloatList"]
		style = kw.pop("style", ROW)
		if style != KV:
			kw.setdefault("action", [SND])
		if prefix:
			kw.setdefault("name", "%s_%d" % (prefix, i))
		inset = 20 if style == KV else 0	# só leitura: alinhada com os rótulos das outras linhas
		m.add(style=style, r=(x + inset, y, w - 2 * inset, rh), **fl(rh), **g, **kw)
		y += rh
	return y


def kv(label, cvar, unit=None, **kw):
	"""linha só de leitura, com o valor de uma cvar"""
	return dict(type=T_TEXT, style=KV, text=label, cvar=cvar, rsUnit=unit, decoration=True, **kw)


def segments(m, x, y, w, items, h=44, group=None, weights=None, prefix="seg", **common):
	"""opções lado a lado; item: (chave, rótulo, extras)"""
	weights = weights or [1] * len(items)
	unit = (w + 6 * (len(items) - 1)) / sum(weights)
	g = dict(group=group, visible=0) if group else {}
	for (key, label, extra), k in zip(items, weights):
		m.add(name="%s_%s" % (prefix, key), type=T_BUTTON, style=SEGMENT, r=(round(x, 1), y, round(unit * k, 1), h), text=label, **g, **common, **extra)
		x += unit * k - 6


def nav(m, groups, act, sel):
	"""coluna da esquerda: [(título, [(chave, rótulo, ação extra ou None)])]"""
	y = 190
	for i, (head, items) in enumerate(groups):
		if i:
			y += 26
		text(m, L + 22, y, 278, 16, head, size=16, font=F_CAPS, color=CYAN)
		y += 24
		for key, label, own in items:
			kw = dict(rsGroupSel=sel(key), action=[SND] + act(key)) if own is None else dict(own)
			m.add(name="cat_" + key, type=T_BUTTON, style=CAT, r=(L, y, 300, 42), text=label, **kw)
			y += 42


def detail(m, y=190, sub=None):
	m.add(name="detail", style=DETAIL, r=(DX, y, DW, 400), rsSub=sub, decoration=True)


def primary(m, name, label, act, x=1554, y=896, w=270, **kw):
	m.add(name=name, type=T_BUTTON, style=PRIMARY, r=(x, y, w, 58), text=label, action=act, **kw)


def ghost(m, name, label, act, x, y, w=None, h=48, **kw):
	w = w or round(label_w(label, "inter-latin-600-normal.ttf", 19) + 56)
	m.add(name=name, type=T_BUTTON, style=GHOST, r=(x, y, w, h), text=label, action=act, **kw)
	return x + w + 10


def panel(m, x, y, w, h, head=None, dark="0.93", color=None, fit=False, **kw):
	"""janela: painel com a faixa em cima e o título; fit: a altura acompanha as opções que aparecem"""
	m.add(name="pn_bg", style=PANEL, r=(x, y, w, h), rsSub="fit" if fit else None, rsUnit=dark, rsColor=color, decoration=True, **kw)
	if head:
		text(m, x + 28, y + 24, w - 56, 38, head, size=34, font=F_DISPB, color=INK + "1", name="pn_t", **kw)


# ------------------------------------------------------------------ menu principal
def main_menu():
	m = Menu("main", True, "Menu principal")
	m.onOpen = ['exec "music music/t2_dpred/ImpBaseB_Action"']
	m.onESC = [ESC, "close all", "open quitMenu"]
	background(m, False, "open")
	m.add(name="wordmark", style=WORDMARK, r=(L, 66, 420, 104), rsUnit="tag", decoration=True)
	items = [
		("servers", tr("NAV_SERVERS", "Servers", "Servidores"), tr("NAV_SERVERS_S", "play with other people", "jogar com outras pessoas"), ["close all", "open joinserver"]),
		("create", tr("NAV_CREATE", "Create game", "Criar partida"), tr("NAV_CREATE_S", "map, mode, rules and bots", "mapa, modo, regras e bots"), ["close all", "open createserver"]),
		("quick", tr("NAV_QUICK", "Quick game", "Jogo rápido"), tr("NAV_QUICK_S", "a map and bots, right away", "um mapa e bots, na hora"), ["close all", "open quickgame"]),
		("profile", tr("NAV_PROFILE", "Character", "Personagem"), tr("NAV_PROFILE_S", "model, saber and profile", "modelo, sabre e perfil"), ["close all", "open playerMenu"]),
		("settings", tr("NAV_SETTINGS", "Settings", "Configurações"), tr("NAV_SETTINGS_S", "video, sound and keys", "vídeo, som e teclas"), ["close all", "open setup_menu"]),
		("resolve", "Resolve", tr("NAV_RESOLVE_S", "rules, HUD and effects", "regras, HUD e efeitos"), ["close all", "open resolve"]),
		("demos", "Demos", tr("NAV_DEMOS_S", "watch recorded games", "assistir a partidas gravadas"), ["close all", "open demo"]),
	]
	y = 268
	for nm, label, sub, act in items:
		m.add(name="nav_" + nm, type=T_BUTTON, style=NAV, r=(84, y, 420, 62), text=label, textscale=4, rsSub=sub, action=[SND] + act)
		y += 62
	m.add(name="nav_quit", type=T_BUTTON, style=NAV, r=(84, y + 20, 420, 56), text=tr("NAV_QUIT", "Quit", "Sair"), textscale=3.4, rsColor=RED,
		  action=['play "sound/weapons/saber/saberoff"', "close all", "open quitMenu"])
	# idioma e versão
	segments(m, 1634, 72, 190, [("en", "EN", dict(rsSel=("ui_rsLang", "en"), action=[SND, "setcvar ui_rsLang en"])),
								("pt", "PT", dict(rsSel=("ui_rsLang", "pt"), action=[SND, "setcvar ui_rsLang pt"]))], prefix="lang")
	text(m, 1024, 126, 800, 24, "*ui_rsVersion", size=16, font=F_MONO, color=INK + "0.7", name="version", textalign=2)
	# regras de agora
	x, w, y = 1354, 470, 602
	m.add(name="st_bg", style=PANEL, r=(x, y, w, 338), decoration=True)
	section(m, x + 28, y + 28, w - 56, tr("MAIN_STATUS", "Current rules", "Regras atuais"))
	preset = [(tr("PRESET_TRAIN", "Training", "Treino"), 1), (tr("PRESET_STD", "Standard", "Padrão"), 2), (tr("PRESET_HARD", "Hardcore", "Hardcore"), 3)]
	bots = [(tr("BOTS_ADDBOT", "/addbot level", "nível do /addbot"), 0), (tr("BOTS_1", "Apprentice", "Aprendiz"), 1), (tr("BOTS_2", "Knight", "Cavaleiro"), 2),
			(tr("BOTS_3", "Master", "Mestre"), 3), (tr("BOTS_4", "Grand Master", "Grão-Mestre"), 4)]
	yy = y + 54
	for i, rw in enumerate([
			dict(text=tr("ST_PRESET", "Preset", "Preset"), type=T_MULTI, cvar="ui_rsPreset", cvarFloatList=preset, rsColor=AMBER),
			dict(text=tr("ST_PERFECT", "Perfect block", "Bloqueio perfeito"), cvar="rs_pbWindow", rsUnit="ms"),
			dict(text="Bots", type=T_MULTI, cvar="rs_botSkill", cvarFloatList=bots),
			dict(text="HUD", type=T_MULTI, cvar="rs_hudStyle", cvarFloatList=HUD_STYLES)]):
		m.add(name="st_%d" % i, style=KV, r=(x + 28, yy, w - 56, 44), decoration=True, **rw)
		yy += 44
	primary(m, "go", tr("PLAY_NOW", "Play", "Jogar"), [SND, "close all", "open createserver"], x + 28, yy + 24, w - 56)
	# jogador
	m.add(name="player", type=T_BUTTON, style=PLAYERCARD, r=(L, 974, 300, 62), action=[SND, "close all", "open playerProfile"])
	for i, (px, label, cv) in enumerate(((430, tr("PF_KILLS_L", "kills", "kills"), "ui_rsPfMainKills"), (560, tr("PF_DUELS_L", "duels", "duelos"), "ui_rsPfMainDuels"))):
		text(m, px, 974, 160, 34, None, size=32, font=F_DISPB, color=CYAN, name="pfm%d" % i, cvar=cv)
		text(m, px, 1008, 160, 26, label, name="pfl%d" % i)
	hints(m, tr("HINTS_MAIN", "UP DOWN:choose|Enter:open|F7:Resolve menu", "UP DOWN:escolher|Enter:abrir|F7:menu do Resolve"))
	return m


HUD_STYLES = [(tr("HUD_1", "Corners only", "Só nos cantos"), 1), (tr("HUD_2", "Full + center bar", "Completa + barra central"), 2)]


# ------------------------------------------------------------------ menu dentro do jogo
def ingame_menu():
	m = Menu("ingame", False, "Menu dentro do jogo (Esc)")
	m.props.append("outOfBoundsClick")
	m.onOpen = ["uiScript setBotButton"]
	m.onESC = [ESC, "uiScript closeingame"]
	background(m, True, "open")
	m.add(name="wordmark", style=WORDMARK, r=(L, 66, 420, 84), decoration=True)
	other = ["0", "1", "2", "3", "4", "5", "6", "8", "9"]
	gt = dict(cvarTest="g_gametype")
	items = [
		dict(name="resume", text=tr("IG_RESUME", "Resume", "Voltar ao jogo"), action=[SND, "uiScript closeingame"]),
		dict(name="join", text=tr("IG_JOIN", "Team", "Equipe"), rsSub=tr("IG_JOIN_S", "play or spectate", "jogar ou assistir"), action=[SND, "open ingame_join"], showCvar=other, slot=1, **gt),
		dict(name="class", text=tr("IG_CLASS", "Class", "Classe"), rsSub=tr("IG_CLASS_S", "team and class", "equipe e classe"), action=[SND, "close ingame", "open ingame_siegeclass"], showCvar=["7"], slot=1, **gt),
		dict(name="player", text=tr("NAV_PROFILE", "Character", "Personagem"), rsSub=tr("IG_PLAYER_S", "model, saber and Force", "modelo, sabre e Força"), action=[SND, "close ingame", "open ingame_player"], showCvar=other, slot=2, **gt),
		dict(name="objectives", text=tr("IG_OBJ", "Objectives", "Objetivos"), rsSub=tr("IG_OBJ_S", "what your team has to do", "o que a sua equipe precisa fazer"),
			 action=[SND, "close ingame", "open ingame_siegeobjectives"], showCvar=["7"], slot=2, **gt),
		dict(name="setup", text=tr("NAV_SETTINGS", "Settings", "Configurações"), rsSub=tr("NAV_SETTINGS_S", "video, sound and keys", "vídeo, som e teclas"), action=[SND, "close ingame", "open ingame_setup"]),
		dict(name="resolve", text="Resolve", rsSub=tr("IG_RESOLVE_S", "rules, HUD and keys", "regras, HUD e teclas"), action=[SND, "close ingame", "open resolve"]),
		dict(name="camera", text=tr("IG_CAMERA", "Camera", "Câmera"), rsSub=tr("IG_CAMERA_S", "adjust it with the game in view", "ajuste vendo o jogo"), action=[SND, "close ingame", "open ingame_camera"]),
		dict(name="svmenu", text=tr("SV_TITLE", "Server", "Servidor"), rsSub=tr("IG_SERVER_S", "account, players and management", "conta, jogadores e administração"), action=[SND, "close ingame", "open rsserver"]),
		dict(name="vote", text=tr("IG_VOTE", "Vote", "Votação"), rsSub=tr("IG_VOTE_S", "answer or call one", "responder ou pedir uma"), action=[SND, "open ingame_vote"], cvarTest="ui_singleplayeractive", disableCvar=["1"]),
		dict(name="addbot", text=tr("IG_BOTS", "Add bot", "Adicionar bot"), rsSub=tr("IG_BOTS_S", "in your own game", "na sua própria partida"), action=[SND, "open ingame_addbot"], cvarTest="sv_running", disableCvar=["0"]),
		dict(name="chat", text=tr("IG_VOICE", "Voice commands", "Comandos de voz"), action=[SND, "close ingame", "open ingame_voicechat"], showCvar=["7"], **gt),
	]
	y, slots = 226, {}
	for it in items:
		s = it.pop("slot", None)
		if s in slots:
			yy = slots[s]
		else:
			yy, y = y, y + 56
			if s:
				slots[s] = yy
		m.add(type=T_BUTTON, style=NAV, r=(84, yy, 420, 56), textscale=3.6, **it)
	m.add(name="leave", type=T_BUTTON, style=NAV, r=(84, y + 22, 420, 52), text=tr("IG_LEAVE", "Leave game", "Sair da partida"), textscale=3.2, rsColor=RED, action=[SND, "open ingame_leave"])
	m.add(name="server", style=SERVERINFO, r=(1374, 190, 450, 400), decoration=True)
	hints(m, tr("HINTS_INGAME", "UP DOWN:choose|Enter:open|Esc:resume", "UP DOWN:escolher|Enter:abrir|Esc:voltar ao jogo"))
	return m


# ------------------------------------------------------------------ câmera
CAM_PRESETS = [("padrao", tr("CAM_P1", "Standard", "Padrão"), 1, tr("CAM_P1_D", "Jedi Academy's camera.", "A câmera do Jedi Academy.")),
			   ("ombro", tr("CAM_P2", "Shoulder", "Ombro"), 2, tr("CAM_P2_D", "Close and to the side, over the shoulder.", "Perto e de lado, por cima do ombro.")),
			   ("cinematica", tr("CAM_P3", "Cinematic", "Cinemática"), 3, tr("CAM_P3_D", "Farther and smoother.", "Mais longe e mais suave.")),
			   ("duelo", tr("CAM_P4", "Duel", "Duelo"), 4, tr("CAM_P4_D", "Higher, to see the whole opponent.", "Mais alta, para ver o adversário inteiro."))]


def cam_rows():
	"""(cvar, rótulo, mínimo, máximo, padrão, descrição)"""
	return [
		("cg_thirdPersonRange", tr("CAM_RANGE", "Distance", "Distância"), 40, 300, 80,
		 tr("CAM_RANGE_D", "How far the camera stays. The server sets the maximum.", "Quanto a câmera fica longe. O servidor define o máximo.")),
		("cg_thirdPersonVertOffset", tr("CAM_VERT", "Height", "Altura"), -40, 80, 16,
		 tr("CAM_VERT_D", "Height of the point the camera looks at.", "Altura do ponto para onde a câmera olha.")),
		("cg_thirdPersonHorzOffset", tr("CAM_SIDE", "Shoulder", "Ombro"), -64, 64, 0,
		 tr("CAM_SIDE_D", "Moves the camera to the side: positive goes right, negative goes left. The server sets the maximum.",
			"Leva a câmera para o lado: positivo vai para a direita, negativo para a esquerda. O servidor define o máximo.")),
		("cg_thirdPersonAngle", tr("CAM_ANGLE", "Angle", "Ângulo"), -180, 180, 0,
		 tr("CAM_ANGLE_D", "Turns the camera around you (180 = from the front).", "Gira a câmera em volta de você (180 = de frente).")),
		("cg_thirdPersonPitchOffset", tr("CAM_PITCH", "Tilt", "Inclinação"), -45, 45, 0,
		 tr("CAM_PITCH_D", "Looks a bit from above (positive) or from below (negative).", "Olha um pouco de cima (positivo) ou de baixo (negativo).")),
		("cg_fov", tr("CAM_FOV", "Field of view", "Campo de visão"), 60, 120, 80,
		 tr("CAM_FOV_D", "How much of the scene fits on screen.", "Quanto da cena cabe na tela.")),
		("cg_thirdPersonCameraDamp", tr("CAM_DAMP", "Camera smoothing", "Câmera suave"), 0, 1, 0.3,
		 tr("CAM_DAMP_D", "Lower = the camera follows you more softly. 100% = no smoothing.", "Menor = a câmera segue você mais macia. 100% = sem suavizar.")),
		("cg_thirdPersonTargetDamp", tr("CAM_TDAMP", "Aim smoothing", "Mira suave"), 0, 1, 0.5,
		 tr("CAM_TDAMP_D", "Lower = the point the camera looks at moves more softly.", "Menor = o ponto para onde a câmera olha anda mais macio.")),
	]

def camera_block(m, x, y, w, group=None, rh=RH, only=None, presets=True):
	"""presets e linhas da câmera; devolve o y depois da última linha"""
	if presets:
		segments(m, x, y, w, [(key, lab, dict(rsSel=("ui_rsCamPreset", str(val)), descText=desc, action=[SND, 'exec "exec resolve_cam_%s.cfg"' % key])) for key, lab, val, desc in CAM_PRESETS],
				 group=group, prefix="campre")
		y += 66
	items = []
	if only is None:
		items.append((T_YESNO, tr("CAM_THIRD", "Third person with every weapon", "Terceira pessoa com todas as armas"), dict(cvar="cg_thirdPerson"),
					  tr("CAM_THIRD_D", "Camera behind the character also with guns and Force (the saber is always in third person).",
						 "Câmera atrás do personagem também com armas e Força (com o sabre ela é sempre em terceira pessoa).")))
	for cv, lab, lo, hi, dv, desc in cam_rows():
		items.append((T_SLIDER, lab, dict(cvarFloat=(cv, dv, lo, hi), action=[SND, "setcvar ui_rsCamPreset 0"]), desc))
	return rows(m, x, y, w, items, rh=rh, group=group, prefix="cam")


CAM_RESET = [SND] + ["setcvar %s %g" % (cv, dv) for cv, _, _, _, dv, _ in cam_rows()] + ["setcvar ui_rsCamPreset 1"]
PHOTO = tr("CAM_PHOTO", "Photo mode", "Photo mode")
PHOTO_D = tr("CAM_PHOTO_D", "Free camera, filters, lights, clean photos and videos. In demos and against bots you pause, step and slow down time.",
			 "Câmera livre, filtros, luzes, fotos limpas e vídeos. Em demos e contra bots você pausa, avança e desacelera o tempo.")


def camera_menu():
	"""painel de câmera dentro do jogo: fica à direita e deixa o jogo à vista"""
	m = Menu("ingame_camera", False, "Câmera (dentro do jogo): painel lateral, o jogo continua visível")
	m.props.append("outOfBoundsClick")
	m.onESC = [ESC, "close ingame_camera", "open ingame"]
	x, y, w = 1244, 96, 580
	panel(m, x, y, w, 730, tr("IG_CAMERA", "Camera", "Câmera"))
	end = camera_block(m, x + 28, y + 82, w - 56, only=1)
	b = ghost(m, "cam_reset", tr("CAM_RESET", "Reset", "Restaurar"), CAM_RESET, x + 28, end + 26, h=58)
	primary(m, "cam_photo", PHOTO, [SND, "close ingame_camera", "uiScript closeingame", 'exec "rs_photo"'], b, end + 26, x + w - 28 - b, descText=PHOTO_D)
	m.add(name="caption", style=CAPTION, r=(x + 28, end + 104, w - 56, 78), decoration=True)
	hints(m, tr("HINTS_CAMERA", "UP DOWN:choose|LEFT RIGHT:change|Esc:back", "UP DOWN:escolher|LEFT RIGHT:mudar|Esc:voltar"))
	return m


# ------------------------------------------------------------------ configurações e teclas
def bind_rows():
	"""abas de teclas: (grupo, rótulo, [(comando, rótulo, descrição)])"""
	B = lambda cmd, k, en, pt, den, dpt: (cmd, tr("K_" + k, en, pt), tr("K_" + k + "_D", den, dpt))
	return [
		("keys_move", tr("KT_MOVE", "Movement", "Movimento"), [
			B("+forward", "FWD", "Walk forward", "Andar para frente", "Moves forward.", "Anda para frente."),
			B("+back", "BACK", "Backpedal", "Andar para trás", "Moves backward.", "Anda para trás."),
			B("+moveleft", "LEFT", "Step left", "Passo à esquerda", "Steps to the left.", "Anda de lado para a esquerda."),
			B("+moveright", "RIGHT", "Step right", "Passo à direita", "Steps to the right.", "Anda de lado para a direita."),
			B("+left", "TURNL", "Turn left", "Virar à esquerda", "Turns left (keyboard look).", "Vira para a esquerda (olhar pelo teclado)."),
			B("+right", "TURNR", "Turn right", "Virar à direita", "Turns right (keyboard look).", "Vira para a direita (olhar pelo teclado)."),
			B("+speed", "WALK", "Walk / run", "Andar / correr", "Held: switches between walking and running. In guard, walking gives Resolve's heavy guard.",
			  "Segurando: troca entre andar e correr. Andar devagar também dá a guarda pesada do Resolve."),
			B("+strafe", "STRAFE", "Sidestep / turn", "Andar de lado / virar", "Held: turning keys step sideways.", "Segurando: as teclas de virar andam de lado."),
			B("+moveup", "JUMP", "Jump", "Pular", "Jumps. Hold for a Force jump.", "Pula. Segure para o pulo da Força."),
			B("+movedown", "CROUCH", "Crouch", "Agachar", "Crouches; with a direction, rolls.", "Agacha; com uma direção, rola."),
		]),
		("keys_action", tr("KT_ACTION", "Combat", "Combate"), [
			B("+attack", "ATTACK", "Attack", "Atacar", "Swings the saber or fires the weapon.", "Golpeia com o sabre ou atira com a arma."),
			B("+altattack", "ALT", "Alternate attack", "Ataque alternativo", "Saber: throws it, staff included (Saber & Blaster Pistol: hold to aim). Firearm aimed: special shot. Bare hands or gun lowered: kick.",
			  "Sabre: arremessa, até o bastão (Saber & Blaster Pistol: segure para mirar). Arma na mira: tiro especial. Mãos livres ou arma baixa: chute."),
			B("saberAttackCycle", "STYLE", "Saber style", "Estilo de luta", "Cycles through your saber styles.", "Troca o estilo de luta do sabre."),
			B("+use", "USE", "Use", "Usar", "Uses doors, buttons and vehicles.", "Usa portas, botões e veículos."),
			B("+button2", "USEITEM", "Use item", "Usar item", "Uses the selected item.", "Usa o item escolhido."),
			B("invnext", "INVN", "Next item", "Próximo item", "Selects the next item.", "Escolhe o próximo item."),
			B("invprev", "INVP", "Previous item", "Item anterior", "Selects the previous item.", "Escolhe o item anterior."),
			B("+lookup", "LOOKU", "Look up", "Olhar para cima", "Tilts the view up.", "Inclina a visão para cima."),
			B("+lookdown", "LOOKD", "Look down", "Olhar para baixo", "Tilts the view down.", "Inclina a visão para baixo."),
			B("+mlook", "MLOOK", "Mouse look", "Olhar com o mouse", "Held: the mouse turns the view.", "Segurando: o mouse vira a visão."),
			B("centerview", "CENTER", "Center view", "Centralizar visão", "Levels the view.", "Nivela a visão."),
		]),
		("keys_weapons", tr("KT_WEAPONS", "Weapons", "Armas"), [
			B("weapon 1", "W1", "Lightsaber", "Sabre de luz", "Draws the saber; with it drawn, turns it on and off. Held: puts it away, hands free. While a swing winds up: feint.",
			  "Saca o sabre; com ele na mão, liga e desliga. Segurar: guarda, mãos livres. Na preparação do golpe: finta."),
			B("weapon 2", "W2", "Blaster pistol", "Pistola blaster", "Readies the blaster pistol.", "Pega a pistola blaster."),
			B("weapon 3", "W3", "E-11 rifle", "Rifle E-11", "Readies the E-11 blaster rifle.", "Pega o rifle blaster E-11."),
			B("weapon 4", "W4", "Disruptor", "Disruptor", "Readies the disruptor rifle.", "Pega o rifle disruptor."),
			B("weapon 5", "W5", "Bowcaster", "Bowcaster", "Readies the Wookiee bowcaster.", "Pega o bowcaster wookiee."),
			B("weapon 6", "W6", "Repeater", "Repetidora", "Readies the heavy repeater.", "Pega a repetidora pesada."),
			B("weapon 7", "W7", "DEMP 2", "DEMP 2", "Readies the DEMP 2.", "Pega a DEMP 2."),
			B("weapon 8", "W8", "Flechette", "Flechette", "Readies the Golan Arms flechette.", "Pega a flechette Golan Arms."),
			B("weapon 13", "W13", "Concussion rifle", "Rifle de concussão", "Readies the concussion rifle.", "Pega o rifle de concussão."),
			B("weapon 9", "W9", "Merr-Sonn launcher", "Lançador Merr-Sonn", "Readies the rocket launcher.", "Pega o lança-foguetes."),
			B("weapon 10", "W10", "Explosives", "Explosivos", "Cycles detonators, mines and charges.", "Troca entre detonadores, minas e cargas."),
			B("weapnext", "WN", "Next weapon", "Próxima arma", "Selects the next weapon.", "Escolhe a próxima arma."),
			B("weapprev", "WP", "Previous weapon", "Arma anterior", "Selects the previous weapon.", "Escolhe a arma anterior."),
		]),
		("keys_force", tr("CH_FORCE", "Force", "Força"), [
			B("force_throw", "PUSH", "Push", "Empurrar", "Force Push. In Resolve it only knocks down when posture is high.",
			  "Empurrão da Força. No Resolve, só derruba com a postura alta."),
			B("force_pull", "PULL", "Pull", "Puxar", "Force Pull. In Resolve it only knocks down when posture is high.",
			  "Puxão da Força. No Resolve, só derruba com a postura alta."),
			B("force_speed", "SPEED", "Speed", "Velocidade", "Force Speed.", "Velocidade da Força."),
			B("force_seeing", "SIGHT", "Sight", "Visão", "Force Sight.", "Visão da Força."),
			B("+useforce", "USEF", "Use Force power", "Usar poder da Força", "Uses the selected Force power.", "Usa o poder da Força escolhido."),
			B("forcenext", "FN", "Next power", "Próximo poder", "Selects the next Force power.", "Escolhe o próximo poder."),
			B("forceprev", "FP", "Previous power", "Poder anterior", "Selects the previous Force power.", "Escolhe o poder anterior."),
			B("force_protect", "PROTECT", "Protect", "Proteção", "Force Protect.", "Proteção da Força."),
			B("force_absorb", "ABSORB", "Absorb", "Absorção", "Force Absorb.", "Absorção da Força."),
			B("force_heal", "HEAL", "Heal", "Cura", "Force Heal.", "Cura da Força."),
			B("force_healother", "TEAMHEAL", "Team heal", "Cura da equipe", "Heals nearby teammates.", "Cura os aliados por perto."),
			B("force_distract", "MIND", "Mind trick", "Truque mental", "Jedi Mind Trick.", "Truque mental Jedi."),
			B("+force_grip", "GRIP", "Grip", "Estrangular", "Force Grip. It never turns sabers off in Resolve.", "Estrangulamento da Força. No Resolve, nunca desliga sabres."),
			B("+force_drain", "DRAIN", "Drain", "Drenar", "Force Drain.", "Dreno da Força."),
			B("+force_lightning", "LIGHT", "Lightning", "Relâmpago", "Force Lightning.", "Relâmpago da Força."),
			B("force_rage", "RAGE", "Rage", "Fúria", "Force Rage.", "Fúria da Força."),
			B("force_forcepowerother", "TEAMF", "Team energize", "Energia da equipe", "Gives Force to nearby teammates.", "Dá Força aos aliados por perto."),
		]),
		("keys_other", tr("KT_OTHER", "Other", "Outros"), [
			B("messagemode", "CHAT", "Chat", "Conversa", "Message to everyone.", "Mensagem para todos."),
			B("messagemode2", "TCHAT", "Team chat", "Conversa da equipe", "Message to your team.", "Mensagem para a sua equipe."),
			B("voicechat", "VOICE", "Voice commands", "Comandos de voz", "Siege voice commands.", "Comandos de voz do Siege."),
			B("+scores", "SCORES", "Scores", "Placar", "Shows the scoreboard.", "Mostra o placar."),
			B("automap_toggle", "MAP", "Map", "Mapa", "Shows the map.", "Mostra o mapa."),
			B("engage_duel", "DUEL", "Challenge to duel", "Desafiar para duelo", "Challenges the player you aim at.", "Desafia o jogador para quem você mira."),
			B("cg_thirdperson !", "3RD", "Third person", "Terceira pessoa", "Switches between first and third person.", "Troca entre primeira e terceira pessoa."),
			B("taunt", "TAUNT", "Taunt", "Provocar", "Taunts.", "Provoca."),
			B("bow", "BOW", "Bow", "Saudar", "Bows.", "Faz uma reverência."),
			B("meditate", "MEDITATE", "Meditate", "Meditar", "Meditates.", "Medita."),
			B("flourish", "FLOURISH", "Flourish", "Floreio", "Spins the saber.", "Gira o sabre."),
			B("gloat", "GLOAT", "Gloat", "Comemorar", "Gloats.", "Comemora."),
		]),
		("keys_resolve", "Resolve", [
			B("+rs_block", "BLOCK", "Block / aim", "Bloquear / mirar",
			  "Saber: hold to defend; pressing close to the impact is a perfect block. Firearm: hold to aim; only then attack shoots.",
			  "Sabre: segure para defender; apertar perto do impacto é o bloqueio perfeito. Arma de fogo: segure para mirar; só assim o ataque atira."),
			B("+altattack", "ALT", "Alternate attack", "Ataque alternativo", "Saber: throws it, staff included (Saber & Blaster Pistol: hold to aim). Firearm aimed: special shot. Bare hands or gun lowered: kick.",
			  "Sabre: arremessa, até o bastão (Saber & Blaster Pistol: segure para mirar). Arma na mira: tiro especial. Mãos livres ou arma baixa: chute."),
			B("weapon 1", "W1", "Lightsaber", "Sabre de luz", "Draws the saber; with it drawn, turns it on and off. Held: puts it away, hands free. While a swing winds up: feint.",
			  "Saca o sabre; com ele na mão, liga e desliga. Segurar: guarda, mãos livres. Na preparação do golpe: finta."),
			B("saberAttackCycle", "STYLE", "Saber style", "Estilo de luta", "Cycles through your saber styles.", "Troca o estilo de luta do sabre."),
			B("+rs_kick", "KICK", "Kick", "Chute",
			  "In every style, to the side you are moving. Right after your perfect block it knocks down and adds Posture. Lowers your guard; 5 s between kicks, even if it misses.",
			  "Em todos os estilos, para o lado em que você anda. Logo depois do seu perfeito, derruba e soma Postura. Baixa a sua guarda; 5 s entre chutes, mesmo errando."),
			B("+rs_grapple", "GRAPPLE", "Grapple (hold)", "Gancho (segure)",
			  "Pulls you to where you aim: a wall, a ledge or a player. Let go to keep the momentum; jump to hop off. Only out of combat and outside duels.",
			  "Puxa você até onde está mirando: parede, beirada ou jogador. Soltar mantém o embalo; pular dá um impulso. Só fora de combate e fora dos duelos."),
			B("rs_dim", "DIM", "Main / Arena", "Principal / Arena", "Changes dimension: the open combat of the map or the Arena, only with those who came in.",
			  "Troca de dimensão: o combate livre do mapa ou a Arena, só com quem entrou nela."),
			B("rs_menu", "RSMENU", "Resolve menu", "Menu do Resolve", "Opens the Resolve options, in the main menu and in game.",
			  "Abre as opções do Resolve, no menu principal e no jogo."),
			B("rs_photo", "PHOTO", "Photo mode", "Photo mode", "Free camera for photos and videos without the interface. Pauses demos and games against bots.",
			  "Câmera livre para fotos e vídeos sem a interface. Pausa demos e partidas contra bots."),
			B("screenshot", "SHOT", "Screenshot", "Captura de tela", "Works with a menu open too. Saved in Documents, My Games, OpenJK (or EternalJK), resolve, screenshots.",
			  "Vale também com um menu aberto. Fica em Documentos, My Games, OpenJK (ou EternalJK), resolve, screenshots."),
		]),
	]

DEF_KEYS = dict(name="rs_defaultkeys", type=T_BUTTON, style=GHOST, rsColor=AMBER, text=tr("DEFAULT_KEYS", "Use recommended keys", "Usar teclas recomendadas"),
				descText=tr("DEFAULT_KEYS_D", "Block on the right mouse button, alternate attack on the wheel button, grapple on G, kick on X if it is free, Resolve menu on F7, Photo mode on F8.",
							"Bloqueio no botão direito, ataque alternativo no botão da rodinha, gancho no G, chute no X se ele estiver livre, menu do Resolve no F7, Photo mode no F8."),
				action=[SND, "uiScript rs_defaultKeys"])


def key_rows(m, group, y, binds, limit, defaults=False):
	"""linhas de tecla; encolhem até caber em limit"""
	rh = min(58, int((limit - y) / len(binds)))
	end = rows(m, CX, y, CW, [dict(kind="bind", cvar=c, text=l, descText=d) for c, l, d in binds], rh=rh, group=group)
	if defaults:
		w = round(label_w(DEF_KEYS["text"], "inter-latin-600-normal.ttf", 19) + 56)
		m.add(group=group, visible=0, r=(CX, end + 20, w, 48), **DEF_KEYS)
		text(m, CX + w + 22, end + 32, 520, 24, "Mouse 2 \xb7 Mouse 3 \xb7 G \xb7 X \xb7 F7 \xb7 F8" if False else tr("DEFAULT_KEYS_S", "Mouse 2 \u00b7 Mouse 3 \u00b7 G \u00b7 X \u00b7 F7 \u00b7 F8", "Mouse 2 \u00b7 Mouse 3 \u00b7 G \u00b7 X \u00b7 F7 \u00b7 F8"),
			 size=18, color=INK + "0.72", group=group, visible=0)


def video_rows():
	on_off = YES_NO
	modes = [(tr("MODE_DESKTOP", "Desktop resolution", "Resolução da área de trabalho"), "desktop")]
	modes += [(r.replace("x", " x "), r) for r in ("1280x720", "1366x768", "1600x900", "1920x1080", "2560x1440", "3840x2160", "2560x1080", "3440x1440",
			  "1280x800", "1680x1050", "1920x1200", "1024x768", "1280x1024", "1600x1200")]
	modes += [(tr("MODE_CUSTOM", "Custom", "Personalizada"), "custom")]
	return [
		dict(kind="sec", text=tr("S_DISPLAY", "Display", "Tela")),
		dict(kind="multi", text=tr("O_DISP", "Display mode", "Modo de tela"), cvar="ui_rsDisplay",
			 cvarFloatList=[(tr("DISP_FULL", "Full screen", "Tela cheia"), 0), (tr("DISP_BORDER", "Borderless full screen", "Tela cheia sem borda"), 1), (tr("DISP_WIN", "Window", "Janela"), 2)],
			 action=[SND, "uiScript rs_displayMode"],
			 descText=tr("O_DISP_D", "Borderless uses the desktop resolution and lets you switch windows without the screen blinking. Needs Apply.",
						 "Sem borda usa a resolução da área de trabalho e deixa trocar de janela sem a tela piscar. Precisa aplicar.")),
		dict(kind="multi", text=tr("O_MODE", "Resolution", "Resolução"), cvar="ui_rsRes", cvarStrList=modes, action=[SND, "uiScript rs_displayRes"],
			 descText=tr("O_MODE_D", "Desktop resolution is the sharpest. Needs Apply.", "A resolução da área de trabalho é a mais nítida. Precisa aplicar.")),
		dict(kind="multi", text=tr("O_VSYNC", "Vertical sync", "Sincronia vertical"), cvar="r_swapInterval", cvarFloatList=on_off,
			 descText=tr("O_VSYNC_D", "Removes tearing; adds a little input delay.", "Tira o rasgo da imagem; adiciona um pouco de atraso.")),
		dict(kind="multi", text=tr("O_FPS", "Frame limit", "Limite de quadros"), cvar="com_maxfps",
			 cvarFloatList=[("60", 60), ("85", 85), ("100", 100), ("125", 125), ("144", 144), ("165", 165), ("240", 240), ("333", 333)],
			 descText=tr("O_FPS_D", "125 or 333 are the classic values for movement in JKA.", "125 ou 333 são os valores clássicos para o movimento no JKA.")),
		dict(kind="slider", text=tr("O_FOV", "Field of view", "Campo de visão"), cvarFloat=("cg_fov", 80, 80, 130),
			 descText=tr("O_FOV_D", "How wide you see. 80 is the game default.", "O quanto você enxerga dos lados. 80 é o padrão do jogo.")),
		dict(kind="slider", text=tr("O_GAMMA", "Brightness", "Brilho"), cvarFloat=("r_gamma", 1, 0.5, 3),
			 descText=tr("O_GAMMA_D", "Overall brightness of the game.", "Brilho geral do jogo.")),
	]


def settings_menu(name, ingame, start):
	on_off = YES_NO
	m = Menu(name, not ingame, "Configurações" + (" (no jogo)" if ingame else ""))
	if ingame:
		esc = ["close " + name, "open ingame"]
		m.props.append("outOfBoundsClick")
	else:
		esc = ["close all", "open main"]
	m.onClose = ["uiScript saveControls"]
	m.onESC = [ESC] + esc
	background(m, ingame)
	title(m, tr("NAV_SETTINGS", "Settings", "Configurações"), esc)

	cats = ["video", "gfx", "sound", "mouse", "keys", "game", "ui"]
	groups = ["set_" + c for c in cats]
	tabs = bind_rows()
	tab_groups = [g for g, _, _ in tabs]

	def show(cat, tab=None):
		cmds = ["hide " + g for g in groups + tab_groups + ["set_apply", "set_hint"]] + ["show set_" + cat, "show " + ("set_keys" if cat == "keys" else "set_hint")]
		if cat == "keys":
			cmds.append("show " + (tab or "keys_move"))
		if cat in ("video", "gfx"):
			cmds.append("show set_apply")
		return cmds

	nav(m, [(tr("CG_IMAGE", "Picture and sound", "Imagem e som"), [("video", tr("C_VIDEO", "Video", "Vídeo"), None), ("gfx", tr("C_GFX", "Graphics", "Gráficos"), None), ("sound", tr("C_SOUND", "Sound", "Som"), None)]),
			(tr("CG_CONTROLS", "Controls", "Controles"), [("mouse", "Mouse", None), ("keys", tr("C_KEYS", "Keys", "Teclas"), None)]),
			(tr("C_GAME", "Game", "Jogo"), [("game", tr("C_GAME", "Game", "Jogo"), None), ("ui", tr("C_UI", "Interface", "Interface"), None),
											 ("resolve", "Resolve", dict(action=[SND, "close " + name, "open resolve"]))])],
		show, lambda c: "set_" + c)

	rows(m, CX, 190, CW, video_rows(), group="set_video")
	rows(m, CX, 190, CW, [
		dict(kind="sec", text=tr("S_GFX", "Graphics", "Gráficos")),
		dict(kind="multi", text=tr("O_PICMIP", "Texture detail", "Detalhe das texturas"), cvar="r_picmip",
			 cvarFloatList=[(tr("V_LOW", "Low", "Baixo"), 3), (tr("V_MED", "Medium", "Médio"), 2), (tr("V_HIGH", "High", "Alto"), 1), (tr("V_MAX", "Maximum", "Máximo"), 0)],
			 descText=tr("O_PICMIP_D", "Maximum keeps textures at full size. Needs Apply.", "Máximo deixa as texturas no tamanho original. Precisa aplicar.")),
		dict(kind="multi", text=tr("O_FILTER", "Texture filter", "Filtro de texturas"), cvar="r_textureMode",
			 cvarStrList=[(tr("V_BILINEAR", "Bilinear", "Bilinear"), "GL_LINEAR_MIPMAP_NEAREST"), (tr("V_TRILINEAR", "Trilinear", "Trilinear"), "GL_LINEAR_MIPMAP_LINEAR")],
			 descText=tr("O_FILTER_D", "Trilinear is smoother at a distance.", "Trilinear fica mais suave à distância.")),
		dict(kind="slider", text=tr("O_ANISO", "Anisotropic filter", "Filtro anisotrópico"), cvarFloat=("r_ext_texture_filter_anisotropic", 16, 1, 16),
			 descText=tr("O_ANISO_D", "Sharp floors and walls at an angle. 16 is the best.", "Chão e paredes nítidos em ângulo. 16 é o melhor.")),
		dict(kind="multi", text=tr("O_AA", "Antialiasing", "Antisserrilhado"), cvar="r_ext_multisample",
			 cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), ("2x", 2), ("4x", 4), ("8x", 8)],
			 descText=tr("O_AA_D", "Smooths jagged edges. Needs Apply.", "Suaviza os serrilhados. Precisa aplicar.")),
		dict(kind="multi", text=tr("O_LOD", "Geometry detail", "Detalhe da geometria"), cvar="r_lodbias",
			 cvarFloatList=[(tr("V_LOW", "Low", "Baixo"), 2), (tr("V_MED", "Medium", "Médio"), 1), (tr("V_HIGH", "High", "Alto"), 0), (tr("V_MAX", "Maximum", "Máximo"), -2)],
			 descText=tr("O_LOD_D", "Model detail at a distance.", "Detalhe dos modelos à distância.")),
		dict(kind="multi", text=tr("O_DLIGHT", "Dynamic lights", "Luzes dinâmicas"), cvar="r_dynamiclight", cvarFloatList=on_off,
			 descText=tr("O_DLIGHT_D", "Lightsabers and shots light up the scene.", "Sabres e tiros iluminam o cenário.")),
		dict(kind="multi", text=tr("O_GLOW", "Glow", "Brilho dos sabres"), cvar="r_dynamicGlow", cvarFloatList=on_off,
			 descText=tr("O_GLOW_D", "Bloom around sabers and lights.", "Halo em volta dos sabres e das luzes.")),
		dict(kind="multi", text=tr("O_FLARES", "Light flares", "Reflexos de luz"), cvar="r_flares", cvarFloatList=on_off,
			 descText=tr("O_FLARES_D", "Lens flares on bright lights.", "Reflexos nas luzes fortes.")),
		dict(kind="multi", text=tr("O_MARKS", "Wall marks", "Marcas nas paredes"), cvar="cg_marks", cvarFloatList=on_off,
			 descText=tr("O_MARKS_D", "Burns and scorch marks from sabers and shots.", "Marcas de sabre e de tiro nas paredes.")),
	], group="set_gfx")
	m.add(name="apply", group="set_apply", type=T_BUTTON, style=PRIMARY, r=(1554, 896, 270, 58), visible=0, text=tr("APPLY", "Apply", "Aplicar"),
		  descText=tr("APPLY_D", "Restarts the video to use the new display and graphics settings.", "Reinicia o vídeo para usar os novos ajustes de tela e gráficos."),
		  action=[SND, 'exec "vid_restart"'])
	rows(m, CX, 190, CW, [
		dict(kind="sec", text=tr("S_SOUND", "Sound", "Som")),
		dict(kind="slider", text=tr("O_VOL", "Effects", "Efeitos"), cvarFloat=("s_volume", 0.8, 0, 1),
			 descText=tr("O_VOL_D", "Sabers, Force and world sounds.", "Sabres, Força e sons do mundo.")),
		dict(kind="slider", text=tr("O_MUSIC", "Music", "Música"), cvarFloat=("s_musicvolume", 0.25, 0, 1),
			 descText=tr("O_MUSIC_D", "Music volume.", "Volume da música.")),
		dict(kind="slider", text=tr("O_VOICE", "Voices", "Vozes"), cvarFloat=("s_volumeVoice", 1, 0, 1),
			 descText=tr("O_VOICE_D", "Character voices and taunts.", "Vozes e provocações dos personagens.")),
		dict(kind="multi", text=tr("O_KHZ", "Sound quality", "Qualidade do som"), cvar="s_khz",
			 cvarFloatList=[(tr("V_LOW", "Low", "Baixo"), 11), (tr("V_HIGH", "High", "Alto"), 22), ("44 kHz", 44)],
			 descText=tr("O_KHZ_D", "Higher sounds better. Applies on the next sound restart.", "Mais alto soa melhor. Vale no próximo reinício do som."),
			 action=[SND, "uiScript update s_khz"]),
	], group="set_sound")
	rows(m, CX, 190, CW, [
		dict(kind="sec", text=tr("S_MOUSE", "Mouse", "Mouse")),
		dict(kind="slider", text=tr("O_SENS", "Sensitivity", "Sensibilidade"), cvarFloat=("sensitivity", 5, 1, 30),
			 descText=tr("O_SENS_D", "How fast the view follows the mouse.", "A velocidade com que a visão segue o mouse.")),
		dict(kind="yesno", text=tr("O_INVERT", "Invert mouse", "Inverter mouse"), cvar="ui_mousePitch",
			 descText=tr("O_INVERT_D", "Moving the mouse up looks down.", "Mover o mouse para cima olha para baixo."),
			 action=[SND, 'uiScript update "ui_mousePitch"']),
		dict(kind="yesno", text=tr("O_FREELOOK", "Free look", "Olhar livre"), cvar="cl_freelook",
			 descText=tr("O_FREELOOK_D", "The mouse always turns the view.", "O mouse sempre vira a visão.")),
		dict(kind="yesno", text=tr("O_SMOOTH", "Smooth mouse", "Suavizar mouse"), cvar="m_filter",
			 descText=tr("O_SMOOTH_D", "Averages mouse movement. Usually best off.", "Faz média do movimento. Em geral é melhor desligado.")),
		dict(kind="yesno", text=tr("O_JOY", "Joystick", "Joystick"), cvar="in_joystick",
			 descText=tr("O_JOY_D", "Looks for a joystick or gamepad.", "Procura um joystick ou controle.")),
	], group="set_mouse")
	segments(m, CX, 186, CW, [(g, label, dict(rsGroupSel=g, action=[SND] + show("keys", g))) for g, label, _ in tabs], group="set_keys", prefix="tab")
	for g, label, binds in tabs:
		key_rows(m, g, 250, binds, 900 if g == "keys_resolve" else 975, defaults=g == "keys_resolve")
	rows(m, CX, 190, CW, [
		dict(kind="sec", text=tr("S_GAME", "Game", "Jogo")),
		dict(kind="yesno", text=tr("O_RUN", "Always run", "Sempre correr"), cvar="cl_run",
			 descText=tr("O_RUN_D", "Runs by default; the walk key walks.", "Corre por padrão; a tecla de andar anda.")),
		dict(kind="multi", text=tr("O_AUTOSW", "Weapon auto switch", "Trocar arma ao pegar"), cvar="cg_autoswitch",
			 cvarFloatList=[(tr("V_NEVER", "Never", "Nunca"), 0), (tr("V_SAFE", "Best safe weapon", "Melhor arma segura"), 1), (tr("V_BEST", "Best weapon", "Melhor arma"), 2)],
			 descText=tr("O_AUTOSW_D", "What happens when you pick up a weapon.", "O que acontece ao pegar uma arma.")),
		dict(kind="yesno", text=tr("O_3RD", "Third person", "Terceira pessoa"), cvar="cg_thirdPerson",
			 descText=tr("O_3RD_D", "Camera behind the character. Best for saber combat.", "Câmera atrás do personagem. A melhor para o sabre.")),
		dict(kind="button", text=tr("O_CROSS", "Crosshair", "Mira"), rsSub=tr("O_CROSS_S", "F7 > Crosshair", "F7 > Mira"),
			 descText=tr("O_CROSS_D", "Choose the crosshair, its size and color.", "Escolher a mira, o tamanho e a cor."), action=[SND, 'exec "rs_menu crosshair"']),
		dict(kind="multi", text=tr("O_NAMES", "Names on aim", "Nome de quem você mira"), cvar="cg_drawCrosshairNames", cvarFloatList=on_off,
			 descText=tr("O_NAMES_D", "Shows the name of the player under the crosshair.", "Mostra o nome do jogador na mira.")),
		dict(kind="multi", text=tr("O_FOOT", "Footsteps", "Passos"), cvar="cg_footsteps",
			 cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("V_SOUNDS", "Sounds", "Sons"), 1), (tr("V_SOUNDSFX", "Sounds and effects", "Sons e efeitos"), 2), (tr("V_ALL", "Everything", "Tudo"), 3)],
			 descText=tr("O_FOOT_D", "Footstep sounds and marks.", "Sons e marcas dos passos.")),
		dict(kind="multi", text=tr("O_FORCEMODEL", "Same model for all", "Mesmo modelo para todos"), cvar="cg_forceModel", cvarFloatList=on_off,
			 descText=tr("O_FORCEMODEL_D", "Shows every player with your model.", "Mostra todos os jogadores com o seu modelo.")),
		dict(kind="multi", text=tr("O_TEAMCHAT", "Team chat only", "Só conversa da equipe"), cvar="cg_teamChatsOnly", cvarFloatList=on_off,
			 descText=tr("O_TEAMCHAT_D", "Hides messages from the other team.", "Esconde as mensagens da outra equipe.")),
		dict(kind="multi", text=tr("O_DL", "Download files", "Baixar arquivos"), cvar="cl_allowDownload", cvarFloatList=on_off,
			 descText=tr("O_DL_D", "Downloads maps and models the server needs.", "Baixa mapas e modelos que o servidor pede.")),
		dict(kind="edit", text=tr("O_NAME", "Player name", "Nome do jogador"), cvar="name", maxChars=35, maxPaintChars=24,
			 descText=tr("O_NAME_D", "Your name in the game. ^ and a digit color it.", "O seu nome no jogo. ^ e um número colorem.")),
	], group="set_game")
	rows(m, CX, 190, CW, [
		dict(kind="sec", text=tr("S_UI", "Interface", "Interface")),
		dict(kind="multi", text=tr("O_LANG", "Language", "Idioma"), cvar="ui_rsLang", cvarStrList=[("English", "en"), (tr("LANG_PT", "Portugu\u00eas", "Portugu\u00eas"), "pt")],
			 descText=tr("O_LANG_D", "Language of the Resolve menus. Changes right away.", "Idioma dos menus do Resolve. Muda na hora.")),
		dict(kind="multi", text=tr("O_FPSSHOW", "Show FPS", "Mostrar FPS"), cvar="cg_drawFPS", cvarFloatList=on_off,
			 descText=tr("O_FPSSHOW_D", "Frames per second in the corner.", "Quadros por segundo no canto.")),
		dict(kind="multi", text=tr("O_TIMER", "Show timer", "Mostrar tempo"), cvar="cg_drawTimer", cvarFloatList=on_off,
			 descText=tr("O_TIMER_D", "Match time in the corner.", "Tempo da partida no canto.")),
		dict(kind="slider", text=tr("O_BGCYCLE", "Background change", "Troca do fundo"), cvarFloat=("ui_rsBgCycle", 24, 8, 60), rsUnit="s",
			 descText=tr("O_BGCYCLE_D", "Seconds between map pictures in the main menu.", "Segundos entre as fotos de mapa no menu principal.")),
	], group="set_ui")
	detail(m)
	hints(m, tr("HINTS_SETTINGS", "Q E:change tab|UP DOWN:choose|Enter:change|Backspace:clear key|Esc:back",
				"Q E:trocar de aba|UP DOWN:escolher|Enter:mudar|Backspace:apagar tecla|Esc:voltar"), group="set_keys", visible=0)
	hints(m, tr("HINTS_RESOLVE", "UP DOWN:choose|LEFT RIGHT:change|Esc:back", "UP DOWN:escolher|LEFT RIGHT:mudar|Esc:voltar"), group="set_hint", visible=0)
	m.onOpen = ["uiScript loadControls", "uiScript rs_displayGet"] + show(start, None)
	return m


# ------------------------------------------------------------------ menu do Resolve
def pct(*v):
	return [(tr("CB_P%d" % n, "%d%%" % n, "%d%%" % n), n) for n in v]


def secs(*v):
	return [(tr("CB_S%d" % n, ("%g s" % (n / 1000)), ("%g s" % (n / 1000)).replace(".", ",")), n) for n in v]


def combat_rows():
	on_off = YES_NO
	return [("sec", tr("CB_GUARD", "Guard", "Guarda")),
		  (T_MULTI, tr("CB_RESUME", "Pressing again at once", "Reapertar em seguida"), dict(cvar="rs_guardResume",
			cvarFloatList=[(tr("CB_RES1", "Time goes on", "O tempo continua"), 1), (tr("CB_RES0", "Starts over", "Começa do zero"), 0)]),
		   tr("CB_RESUME_D", "Letting go and pressing again within 0.4 s, after a guard that blocked nothing, does not renew the guard time.",
			  "Soltar e apertar de novo em menos de 0,4 s, depois de uma guarda que não defendeu nada, não renova o tempo da guarda.")),
		  (T_MULTI, tr("CB_FREE", "Free after a block", "Livre depois de defender"), dict(cvar="rs_guardFree", cvarFloatList=on_off),
		   tr("CB_FREE_D", "Whoever blocked a saber blow, perfect or normal, can press again at once with a fresh guard, perfect included.",
			  "Quem defendeu um golpe de sabre, no perfeito ou no normal, reaperta na hora com a guarda nova e direito ao perfeito.")),
		  (T_MULTI, tr("CB_HEAVY", "Heavy guard", "Guarda pesada"), dict(cvar="rs_heavyStill",
			cvarFloatList=[(tr("CB_HV0", "Walk key only", "Só com a tecla de andar"), 0), (tr("CB_HV1", "Also standing still", "Também parado"), 1)]),
		   tr("CB_HEAVY_D", "The heavy guard costs half the Posture. Standing still, Posture recovers faster either way.",
			  "A guarda pesada custa metade da Postura. Parado, a Postura cai mais rápido de qualquer jeito.")),
		  (T_MULTI, tr("CB_LIGHT", "Blocks Lightning", "Defende o Relâmpago"), dict(cvar="rs_lightningBlock",
			cvarFloatList=[(tr("CB_LG0", "Never (JKA)", "Nunca (JKA)"), 0), (tr("CB_LG1", "Any Saber Defense", "Qualquer Defesa"), 1), (tr("CB_LG2", "Saber Defense 2+", "Defesa de sabre 2+"), 2), (tr("CB_LG3", "Saber Defense 3", "Defesa de sabre 3"), 3)]),
		   tr("CB_LIGHT_D", "Facing it with the guard up, or in a swingblock, Force Lightning deals no damage. It spends 10 Force points per second; with no Force left, it hurts.",
			  "De frente, com a guarda erguida ou no swingblock, o Relâmpago da Força não causa dano. Gasta 10 pontos de Força por segundo; sem Força, ele passa.")),
		  ("sec", tr("CB_SWING", "Swings and feint", "Golpes e finta")),
		  (T_MULTI, tr("CB_REPEAT", "Same direction, each time", "Mesma direção, a cada golpe"), dict(cvar="rs_repeatDrop",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("CB_M10", "-10% Posture", "-10% de Postura"), 10), (tr("CB_M20", "-20% Posture", "-20% de Postura"), 20), (tr("CB_M30", "-30% Posture", "-30% de Postura"), 30)]),
		   tr("CB_REPEAT_D", "Swings in a row in the same direction press less: 15, 12, 9, 6. Changing direction, or 3 s without swinging, goes back to 15.",
			  "Golpes seguidos na mesma direção pressionam menos: 15, 12, 9, 6. Mudar a direção, ou 3 s sem golpear, volta a 15.")),
		  (T_MULTI, tr("CB_FEINT", "Feint works up to", "Finta possível até"), dict(cvar="rs_feintLimit",
			cvarFloatList=[(tr("CB_NOFEINT", "No feint", "Sem finta"), 0)] + pct(40, 50, 60, 70, 80, 85, 90, 100)),
		   tr("CB_FEINT_D", "How much of the swing can still be canceled, before the blade arrives. The time depends on the style.",
			  "Que parte do golpe ainda dá para cancelar, antes de a lâmina chegar. O tempo depende do estilo.")),
		  (T_MULTI, tr("CB_COST", "Feint cost", "Custo da finta"), dict(cvar="rs_feintPosture",
			cvarFloatList=[(tr("CB_FREEF", "Free", "De graça"), 0), (tr("CB_C2", "2, 4, 6, 8...", "2, 4, 6, 8..."), 2), (tr("CB_C4", "4, 8, 12, 16...", "4, 8, 12, 16..."), 4), (tr("CB_C6", "6, 12, 18, 24...", "6, 12, 18, 24..."), 6)]),
		   tr("CB_COST_D", "Posture each feint in a row costs. After 3 s without feinting it goes back to the first.",
			  "Postura que cada finta seguida custa. Depois de 3 s sem fintar, volta ao custo da primeira.")),
		  ("sec", tr("CB_KICK", "Kick", "Chute")),
		  (T_MULTI, tr("CB_KICKKEY", "Kick on its own key", "Chute na tecla própria"), dict(cvar="rs_kick", cvarFloatList=on_off),
		   tr("CB_KICKKEY_D", "Every style kicks, and the staff throws with the alternate attack. Off: only the staff kicks, as in JKA. Set the key in Keys.",
			  "Todos os estilos chutam, e o bastão arremessa no ataque alternativo. Desligado: só o bastão chuta, como no JKA. Defina a tecla em Teclas.")),
		  (T_MULTI, tr("CB_KWAIT", "Wait between kicks", "Espera entre chutes"), dict(cvar="rs_kickWait", cvarFloatList=[(tr("CB_NOWAIT", "None", "Nenhuma"), 0)] + secs(2000, 3000, 4000, 5000, 7000, 10000)),
		   tr("CB_KWAIT_D", "Also counts when the kick misses.", "Conta também quando o chute erra.")),
		  (T_MULTI, tr("CB_KPERF", "After a perfect block", "Depois de um perfeito"), dict(cvar="rs_kickPerfect",
			cvarFloatList=[(tr("CB_K%d" % n, "+%d Posture" % n, "+%d de Postura" % n), n) for n in (5, 10, 15, 20, 25)]),
		   tr("CB_KPERF_D", "Posture the kick adds to whoever just took a perfect block. They also fall, unless it breaks their Posture.",
			  "Postura que o chute soma em quem acabou de levar um perfeito. Ele também cai, a não ser que a Postura quebre.")),
		  (T_MULTI, tr("CB_KROLL", "Roll after a kick", "Rolar depois do chute"), dict(cvar="rs_kickRoll", cvarFloatList=[(tr("CB_R250", "From 0.25 s", "A partir de 0,25 s"), 250), (tr("CB_R350", "From 0.35 s", "A partir de 0,35 s"), 350), (tr("CB_R400", "From 0.4 s", "A partir de 0,4 s"), 400),
			(tr("CB_R500", "From 0.5 s", "A partir de 0,5 s"), 500), (tr("CB_R700", "From 0.7 s", "A partir de 0,7 s"), 700)]),
		   tr("CB_KROLL_D", "How soon whoever fell to a kick can roll away. Other falls: 0.7 s.", "Em quanto tempo quem caiu por um chute pode sair rolando. Outras quedas: 0,7 s.")),
		  ("sec", tr("CB_POST", "Broken guard and recovery", "Quebra e recuperação da Postura")),
		  (T_MULTI, tr("CB_BRKT", "Broken for", "Tempo da quebra"), dict(cvar="rs_breakTime", cvarFloatList=secs(1000, 1500, 2000, 2500, 3000)),
		   tr("CB_BRKT_D", "How long a broken guard leaves you open (default 1.5 s). The first 0.6 s are standing still; then you can walk slowly.",
			  "Quanto tempo a Postura quebrada deixa você aberto (padrão 1,5 s). Os primeiros 0,6 s são parado; depois dá para andar devagar.")),
		  (T_MULTI, tr("CB_BRKP", "After the break", "Depois da quebra"), dict(cvar="rs_breakPosture",
			cvarFloatList=[(tr("CB_BP0", "Back to zero", "Volta a zero"), 0)] + pct(50, 75) + [(tr("CB_BP100", "Stays full", "Continua cheia"), 100)]),
		   tr("CB_BRKP_D", "Posture you come out with. 1 s later it falls 15 points per second, half while you swing. Being attacked or blocked freezes it for the wait below.",
			  "Postura com que você sai. 1 s depois ela cai 15 pontos por segundo, metade golpeando. Ser atacado ou defendido trava a queda pela espera abaixo.")),
		  (T_MULTI, tr("CB_DELAY", "Starts after", "Começa depois de"), dict(cvar="rs_postureDelay", cvarFloatList=secs(1000, 1500, 2000, 2500, 3000, 3500, 4000)),
		   tr("CB_DELAY_D", "Time without gaining Posture before it starts to fall.", "Tempo sem ganhar Postura até ela começar a cair.")),
		  (T_MULTI, tr("CB_DECAY", "Falls per second", "Cai por segundo"), dict(cvar="rs_postureDecay", cvarFloatList=[(tr("CB_D%d" % n, str(n), str(n)), n) for n in range(1, 11)]),
		   tr("CB_DECAY_D", "Faster in guard standing still or walking; slower running, swinging or wounded.", "Mais rápido na guarda, parado ou devagar; mais lento correndo, golpeando ou ferido."))]


def hud_rows():
	on_off = YES_NO
	return [
		("sec", tr("H_FOOT", "On foot", "A pé")),
		(T_MULTI, tr("O_HUDSTYLE", "HUD style", "Estilo da HUD"), dict(cvar="rs_hudStyle", cvarFloatList=HUD_STYLES),
		 tr("O_HUDSTYLE_D", "Health, armor and Force in the corner. Posture sits at the bottom center, or in the corner with the rest.",
			"Vida, escudo e Força no canto. A Postura fica no centro, embaixo, ou no canto com o resto.")),
		(T_YESNO, tr("H_RING", "Guard ring", "Anel de guarda"), dict(cvar="rs_hudRing"),
		 tr("H_RING_D", "Ring around the crosshair while you guard: white while it is still a perfect block, then cyan, then red.", "Anel em volta da mira enquanto você guarda: branco enquanto ainda é perfeito, depois ciano, depois vermelho.")),
		(T_YESNO, tr("H_ENEMY", "Others' Posture", "Postura dos outros"), dict(cvar="rs_hudEnemy"),
		 tr("H_ENEMY_D", "Small Posture bar and the name above opponents.", "Barra pequena de Postura e o nome sobre os adversários.")),
		(T_YESNO, tr("H_TEXT", "Result labels", "Etiquetas de resultado"), dict(cvar="rs_hudText"),
		 tr("H_TEXT_D", "PERFECT, BLOCK +15, POOR +40 under the crosshair.", "PERFEITO, BLOQUEIO +15, RUIM +40 abaixo da mira.")),
		(T_YESNO, tr("H_TIMING", "Last 10 guards (training)", "10 guardas (modo treino)"), dict(cvar="rs_hudTiming"),
		 tr("H_TIMING_D", "The timing of each block, the last ten, perfect blocks in a row and your average.", "O tempo de cada bloqueio, os dez últimos, os perfeitos seguidos e a sua média.")),
		(T_MULTI, tr("H_FLASH", "Perfect block flash", "Flash do perfeito"), dict(cvar="rs_hudFlash", cvarFloatList=FLASH), FLASH_D),
		(T_YESNO, tr("H_CB", "Colorblind mode", "Modo daltônico"), dict(cvar="rs_hudColorblind"),
		 tr("H_CB_D", "Patterns instead of colors.", "Padrões no lugar das cores.")),
		("sec", tr("H_VEH", "Vehicles", "Veículos")),
		(T_MULTI, tr("H_VEHHUD", "Vehicle HUD", "HUD de veículos"), dict(cvar="rs_hudVehicle",
			cvarFloatList=[(tr("H_VEH1", "Game's 3D model", "Modelo 3D do jogo"), 1), (tr("H_VEH2", "Resolve drawing", "Desenho do Resolve"), 2), (tr("H_VEH0", "Bars only", "Só as barras"), 0)]),
		 tr("H_VEHHUD_D", "Speeders, ships, AT-ST and mounts. The model shows where the damage is, side by side.", "Speeders, naves, AT-ST e montarias. O modelo mostra onde está o dano, lado por lado.")),
		(T_YESNO, "Radar", dict(cvar="cg_drawRadar"), tr("H_RADAR_D", "Players and vehicles around you, and the missiles coming at you.", "Jogadores e veículos em volta, e os mísseis que vêm na sua direção.")),
		(T_YESNO, tr("H_LEAD", "Lead point", "Ponto de antecipação do tiro"), dict(cvar="rs_hudLead"),
		 tr("H_LEAD_D", "Diamond ahead of a moving target: shooting there hits.", "Losango à frente do alvo em movimento: atirar ali acerta.")),
		("sec", tr("H_SIZE", "Size", "Tamanho")),
		(T_SLIDER, "HUD", dict(cvarFloat=("rs_hudScale", 1, 0.5, 2)), tr("H_SCALE_D", "Size of the whole HUD.", "Tamanho da HUD inteira.")),
		(T_SLIDER, "Chat", dict(cvarFloat=("rs_hudChatScale", 1, 0.5, 2)), tr("H_CHAT_D", "Size of the chat text (/rs_hudChatScale).", "Tamanho do texto do chat (/rs_hudChatScale).")),
	]


FLASH = [(tr("OFF", "Off", "Desligado"), 0), (tr("FLASH_1", "Screen edge", "Borda da tela"), 1), (tr("FLASH_2", "Crosshair", "Mira"), 2)]
FLASH_D = tr("H_FLASH_D", "Flash on a perfect block, and in red when your Posture breaks: around the screen, a ring opening from the crosshair, or none.",
			 "Clarão no bloqueio perfeito, e em vermelho quando a sua Postura quebra: na borda da tela, um anel que abre a partir da mira, ou nenhum.")


def cross_rows():
	on_off = YES_NO
	own = dict(cvarTest="rs_crosshairColor", hideCvar=["0"])
	return [
		(T_SLIDER, tr("X_SIZE", "Size", "Tamanho"), dict(cvarFloat=("cg_crosshairSize", 24, 6, 64)), tr("X_SIZE_D", "Size of the crosshair.", "Tamanho da mira.")),
		(T_SLIDER, tr("X_ALPHA", "Opacity", "Opacidade"), dict(cvarFloat=("rs_crosshairAlpha", 1, 0.1, 1)), tr("X_ALPHA_D", "How solid the crosshair looks.", "O quanto a mira é opaca.")),
		(T_MULTI, tr("X_DYN", "Follows the aim point", "Acompanha o ponto mirado"), dict(cvar="cg_dynamicCrosshair", cvarFloatList=on_off),
		 tr("X_DYN_D", "On: sits where your attack really goes, in third person too. Off: always in the center.", "Ligado: fica onde o ataque vai de verdade, também em terceira pessoa. Desligado: sempre no centro.")),
		(T_MULTI, tr("X_ATTACK", "During saber swings", "Durante o golpe"), dict(cvar="rs_crosshairAttack",
			cvarFloatList=[(tr("X_HIDE", "Hidden", "Escondida"), 0), (tr("X_SHOW", "Shown", "À mostra"), 1)]),
		 tr("X_ATTACK_D", "Hides the crosshair while you swing the saber.", "Esconde a mira enquanto você golpeia com o sabre.")),
		(T_MULTI, tr("H_FLASH", "Perfect block flash", "Flash do perfeito"), dict(cvar="rs_hudFlash", cvarFloatList=FLASH), FLASH_D),
		(T_MULTI, tr("X_COLOR", "Color", "Cor"), dict(cvar="rs_crosshairColor",
			cvarFloatList=[(tr("X_C0", "By target", "Pelo alvo"), 0), (tr("X_C1", "Mine", "Minha"), 1), (tr("X_C2", "Mine + target", "Minha + alvo"), 2)]),
		 tr("X_COLOR_D", "By target: white, red on enemies, green on allies. Mine: always your color. Mine + target: yours, and by target when someone is in sight.",
			"Pelo alvo: branca, vermelha no inimigo, verde no aliado. Minha: sempre a sua cor. Minha + alvo: a sua, e pelo alvo quando há alguém na mira.")),
		(T_SLIDER, tr("X_R", "Red", "Vermelho"), dict(cvarFloat=("rs_crosshairR", 63, 0, 255), **own), tr("X_RGB_D", "Your crosshair color.", "A cor da sua mira.")),
		(T_SLIDER, tr("X_G", "Green", "Verde"), dict(cvarFloat=("rs_crosshairG", 224, 0, 255), **own), tr("X_RGB_D", "Your crosshair color.", "A cor da sua mira.")),
		(T_SLIDER, tr("X_B", "Blue", "Azul"), dict(cvarFloat=("rs_crosshairB", 255, 0, 255), **own), tr("X_RGB_D", "Your crosshair color.", "A cor da sua mira.")),
	]


def gun_rows():
	on_off = YES_NO
	return [("sec", tr("G_AIM", "Aiming", "Na mira")),
		  (T_MULTI, tr("G_ZOOM", "Zoom", "Zoom"), dict(cvar="rs_gunZoom",
			cvarFloatList=[(tr("G_Z0", "None", "Sem zoom"), 1), (tr("G_Z1", "Light", "Leve"), 0.8), (tr("G_Z2", "Medium", "Médio"), 0.65), (tr("G_Z3", "Strong", "Forte"), 0.5)]),
		   tr("G_ZOOM_D", "How much closer the view gets while you hold block with a gun. The mouse slows down along with it.",
			  "O quanto a vista aproxima enquanto você segura o bloqueio com a arma. O mouse desacelera junto.")),
		  (T_MULTI, tr("G_RET", "Weapon reticle", "Mira da arma"), dict(cvar="rs_aimReticle", cvarFloatList=on_off),
		   tr("G_RET_D", "Each gun has its own reticle around the dot. It opens as far as the shot can stray in the air or before you slow down, and shows the charge of held shots.",
			  "Cada arma tem a sua, em volta do ponto. Ela abre até onde o tiro pode ir no ar ou antes de você frear, e mostra a carga do tiro segurado.")),
		  (T_SLIDER, tr("G_DIM", "Dot with gun lowered", "Ponto com a arma baixa"), dict(cvarFloat=("rs_aimDim", 0.35, 0, 1)),
		   tr("G_DIM_D", "How visible the crosshair is while you are not aiming.", "O quanto a mira aparece enquanto você não está mirando.")),
		  (T_MULTI, tr("G_CAM", "Shoulder camera", "Câmera no ombro"), dict(cvar="rs_aimCam", cvarFloatList=on_off),
		   tr("G_CAM_D", "Third person: the camera comes closer and over the shoulder while you aim.", "Terceira pessoa: a câmera chega perto, por cima do ombro, enquanto você mira.")),
		  ("sec", tr("FX_HOLSTER", "Holster", "Coldre")),
		  (T_MULTI, tr("G_HOLS", "Put gun away by itself", "Guardar a arma sozinho"), dict(cvar="rs_gunHolster",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("GH_4", "After 4 s", "Após 4 s"), 4), (tr("GH_8", "After 8 s", "Após 8 s"), 8), (tr("GH_15", "After 15 s", "Após 15 s"), 15), (tr("GH_30", "After 30 s", "Após 30 s"), 30)],
			cvarTest="rs_holster", hideCvar=["0"]),
		   tr("G_HOLS_D", "Without aiming or shooting for a while, the pistol goes to the leg and bigger guns to the back. Aiming brings it back at once.",
			  "Sem mirar nem atirar por um tempo, a pistola vai para a perna e as armas maiores para as costas. Mirar traz de volta na hora.")),
		  ("sec", tr("G_RULES", "Server rules", "Regras do servidor"))] + [
		kv(tr("KV_GSPREAD", "Spread in the air or running (degrees)", "Dispersão no ar ou correndo (graus)"), "rs_gunRunSpread"),
		kv(tr("KV_GPERF", "Perfectly returned shot", "Tiro devolvido no perfeito"), "rs_gunPerfectMult", "%"),
		("text", tr("G_NOTE", "Hold block to aim (you walk): attack shoots, alternate attack is the special shot. Without aiming: attack punches, alternate attack kicks.",
				  "Segure o bloqueio para mirar (você anda): ataque atira, ataque alternativo é o tiro especial. Sem mirar: ataque é soco, alternativo é chute."), 60)]


def pistol_rows():
	return [("sec", tr("RC_PISTOL", "Saber & Blaster Pistol", "Saber & Blaster Pistol")),
		  (T_MULTI, tr("P_STYLE", "Fighting styles", "Estilos de luta"), dict(cvar="rs_styleMain",
			cvarFloatList=[("@RS_ST_CLASSIC", 0), ("Desann + 1", 4), ("Tavion + 1", 5), ("Saber & Blaster Pistol", 6)]),
		   tr("P_STYLE_D", "Only Saber & Blaster Pistol carries the pistol; in the others, alternate attack throws the saber. With one saber. Also in Character > Saber.",
			  "Só o Saber & Blaster Pistol leva a pistola; nos outros, o ataque alternativo arremessa o sabre. Com um sabre. Também em Personagem > Sabre.")),
		  (T_MULTI, tr("P_BASE", "Saber swings", "Golpes de sabre"), dict(cvar="rs_pistolStyle", cvarFloatList=[("Desann", 4), ("Tavion", 5)]),
		   tr("P_BASE_D", "Whose swings Saber & Blaster Pistol uses. It is the only style of the set: the style key does not change it.",
			  "De quem são os golpes do Saber & Blaster Pistol. É o único estilo do conjunto: a tecla de estilo não troca.")),
		  ("sec", tr("G_AIM", "Aiming", "Na mira")),
		  (T_MULTI, tr("P_POSE", "Pose", "Pose"), dict(cvar="rs_pistolPose",
			cvarFloatList=[(tr("P_POSE1", "1: saber held back", "1: sabre recolhido"), 1), (tr("P_POSE2", "2: saber at the side", "2: sabre ao lado"), 2)]),
		   tr("P_POSE_D", "How your character stands while aiming; everyone sees it. The shot is the same in both.",
			  "Como o seu personagem fica ao mirar; todos veem. O tiro é igual nas duas.")),
		  (T_MULTI, tr("P_CAM", "Camera", "Câmera"), dict(cvar="rs_pistolCam",
			cvarFloatList=[(tr("P_CAM0", "Left shoulder", "Ombro esquerdo"), 0), (tr("P_CAM1", "Right shoulder", "Ombro direito"), 1)]),
		   tr("P_CAM_D", "Which shoulder the camera goes to while you aim. The pistol is in the left hand. Needs the shoulder camera (Firearms).",
			  "Para qual ombro a câmera vai enquanto você mira. A pistola fica na mão esquerda. Precisa da câmera no ombro (Armas de fogo)."))] + [
		("text", tr("P_NOTE", "Hold alternate attack to draw the pistol and aim; attack shoots. Block drops the aim and raises the guard at once. Zoom and reticle are the ones in Firearms.",
				  "Segure o ataque alternativo para puxar a pistola e mirar; o ataque atira. O bloqueio desfaz a mira e ergue a guarda na hora. O zoom e a mira da arma são os de Armas de fogo."), 60)]


def duel_rows():
	on_off = YES_NO
	msg = dict(maxChars=100, maxPaintChars=26)
	msg_d = tr("D_MSG_D", "Sent by itself in the chat. Empty: nothing is sent. {name} becomes your opponent's name.",
			   "Vai sozinha para o chat. Vazia: nada é enviado. {nome} vira o nome do adversário.")
	return [("sec", tr("D_SEC", "Private duels", "Duelos privados")),
		  (T_MULTI, tr("D_VIEW", "Other players' duels", "Duelos dos outros"), dict(cvar="rs_duelView",
			cvarFloatList=[(tr("D_V0", "Visible", "Visíveis"), 0), (tr("D_V1", "Translucent", "Translúcidos"), 1), (tr("D_V2", "Hidden", "Escondidos"), 2)]),
		   tr("D_VIEW_D", "Duelists are in a dimension of their own: you walk through them and cannot get in the way. Hidden also silences them.",
			  "Quem duela está numa dimensão própria: você atravessa e não atrapalha. Escondidos também ficam sem som.")),
		  (T_MULTI, tr("D_GLOW", "Glow on the duelists", "Brilho nos duelistas"), dict(cvar="rs_duelGlow", cvarFloatList=on_off),
		   tr("D_GLOW_D", "The glow around you and your opponent during your own duel.", "O brilho em volta de você e do adversário durante o seu duelo.")),
		  (T_MULTI, tr("D_HUD", "Duel notices and score", "Avisos e placar do duelo"), dict(cvar="rs_hudDuel", cvarFloatList=on_off),
		   tr("D_HUD_D", "Dimension change, wins against each opponent and how long until you can challenge.", "Troca de dimensão, vitórias contra cada adversário e quanto falta para poder desafiar.")),
		  ("sec", tr("D_MSG", "Automatic chat messages", "Mensagens automáticas no chat")),
		  (T_EDIT, tr("D_M0", "Joining the server", "Ao entrar no servidor"), dict(cvar="rs_msgEnter", **msg), msg_d),
		  (T_EDIT, tr("D_M1", "Starting a duel", "Ao começar um duelo"), dict(cvar="rs_msgDuelStart", **msg), msg_d),
		  (T_EDIT, tr("D_M2", "Winning a duel", "Ao vencer um duelo"), dict(cvar="rs_msgDuelWin", **msg), msg_d),
		  (T_EDIT, tr("D_M3", "Losing a duel", "Ao perder um duelo"), dict(cvar="rs_msgDuelLose", **msg), msg_d),
		  (T_MULTI, tr("D_TO", "Duel messages go to", "Mensagens de duelo vão para"), dict(cvar="rs_msgDuelTo",
			cvarFloatList=[(tr("D_TO0", "Everyone", "Todos"), 0), (tr("D_TO1", "The opponent only", "Só o adversário"), 1)]),
		   tr("D_TO_D", "Who reads the three duel messages.", "Quem lê as três mensagens de duelo."))] + [
		("sec", SERVER_RULES),
		kv(tr("KV_DCALM", "Without fighting before a duel", "Sem lutar antes de duelar"), "rs_duelCalm", "ms"),
		kv(tr("KV_DDIST", "Distance that cancels the duel", "Distância que cancela o duelo"), "rs_duelDistance")]


SERVER_RULES = tr("G_RULES", "Server rules", "Regras do servidor")
DUEL_NOTE = tr("D_DIM2", "Duel: a copy of the map just for the two who accepted. Nobody else's blows, shots, Force or sounds reach them. Both start with full health, and the winner returns with it full.",
			   "Duelo: o mesmo mapa, só para os dois que aceitaram. Golpes, tiros, Força e sons dos outros não chegam lá. Os dois começam com a vida cheia, e quem vence volta com ela cheia.")


def arena_rows():
	bots_d = tr("A_BOTS_D", "Takes you there if you are not in the Arena yet, and brings the nearest bots along. The others stay in the Main dimension.",
				"Leva você para lá, se ainda não estiver na Arena, e os bots mais perto vão junto. Os outros ficam na Principal.")
	acts = (
		("go", tr("A_GO", "Go to the Arena / back to the Main", "Ir para a Arena / voltar à Principal"), "rs_dim",
		 tr("A_GO_D", "The same map in another dimension, only with those who came in. Bots stay where they are.",
			"O mesmo mapa em outra dimensão, só com quem entrou nela. Os bots ficam onde estão.")),
		("b1", tr("A_B1", "Arena with 1 bot", "Arena com 1 bot"), "rs_dim arena 1", bots_d),
		("b3", tr("A_B3", "Arena with 3 bots", "Arena com 3 bots"), "rs_dim arena 3", bots_d),
		("ball", tr("A_BALL", "Arena with every bot", "Arena com todos os bots"), "rs_dim arena 32", bots_d),
		("mall", tr("A_MALL", "Main with every bot", "Principal com todos os bots"), "rs_dim main 32",
		 tr("A_MALL_D", "Takes you to the Main dimension, if you are not there yet, and brings back every bot left in the Arena.",
			"Leva você à Principal, se ainda não estiver nela, e traz de volta todos os bots que ficaram na Arena.")))
	return [("sec", tr("A_SEC", "Change dimension", "Trocar de dimensão"))] + [
		dict(kind="button", name="arena_" + key, text=lab, descText=desc, action=[SND, "uiScript rs_close", 'exec "%s"' % cmd]) for key, lab, cmd, desc in acts] + [
		("sec", tr("D_DIM", "Dimensions", "Dimensões")),
		("text", tr("D_DIM1", "Main: the map's open combat, with everyone.", "Principal: o combate livre do mapa, com todo mundo."), 26),
		("text", tr("D_DIM3", "Arena: free combat too, but only with those who came in. The Main one can't see, hear or hit it. FFA and Team FFA.",
					"Arena: também é combate livre, mas só com quem entrou. A Principal não vê, não ouve e não acerta. FFA e Team FFA."), 52),
		("text", DUEL_NOTE, 52),
		("sec", SERVER_RULES),
		kv(tr("KV_ACALM", "Without fighting a player before changing", "Sem lutar com alguém antes de trocar"), "rs_arenaCalm", "ms")]


def feel_rows():
	on_off = YES_NO
	return [("sec", tr("FE_GUARD", "Weight of the guard", "Peso da guarda")),
		  (T_MULTI, tr("FE_SHAKE", "Camera shake", "Tremor da câmera"), dict(cvar="rs_shake",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("FE_S1", "Light", "Leve"), 0.5), (tr("FE_S2", "Normal", "Normal"), 1), (tr("FE_S3", "Strong", "Forte"), 1.5)]),
		   tr("FE_SHAKE_D", "Every block shakes the view a little, more as your Posture fills up, above all after 80. A perfect block and a broken guard shake it the most. Your aim does not move.",
			  "Cada defesa treme um pouco a vista, mais conforme a sua Postura enche, principalmente depois de 80. O perfeito e a guarda quebrada tremem mais. A sua mira não sai do lugar.")),
		  (T_MULTI, tr("FE_CONTACT", "Blades meet on a block", "Lâminas se encostam na defesa"), dict(cvar="rs_contact", cvarFloatList=on_off),
		   tr("FE_CONTACT_D", "When a swing is blocked, the two blades meet, and the sparks and the sound come from where they cross. Only what you see and hear changes: timing, damage and Posture are the same.",
			  "Quando um golpe é defendido, as duas lâminas se encostam, e a faísca e o som saem do cruzamento. Só muda o que você vê e ouve: tempo, dano e Postura são os mesmos.")),
		  (T_MULTI, tr("FE_STOP", "Impact pause", "Parada no impacto"), dict(cvar="rs_contactStop",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("FE_S1", "Light", "Leve"), 0.5), (tr("FE_S2", "Normal", "Normal"), 1), (tr("FE_S3", "Strong", "Forte"), 1.5)]),
		   tr("FE_STOP_D", "The blocked swing stops for an instant where the blades meet, longer on a perfect block.",
			  "O golpe defendido para por um instante onde as lâminas se encostam, mais tempo no perfeito.")),
		  (T_MULTI, tr("FE_BODY", "Body recoil", "Tranco do corpo"), dict(cvar="rs_contactBody",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("FE_S1", "Light", "Leve"), 0.5), (tr("FE_S2", "Normal", "Normal"), 1), (tr("FE_S3", "Strong", "Forte"), 1.6)]),
		   tr("FE_BODY_D", "The whole body gives way when the blades clash: whoever swings into a perfect block is thrown back, whoever blocks badly yields.",
			  "O corpo todo cede quando as lâminas se chocam: quem bate num bloqueio perfeito é jogado para trás, quem defende mal cede.")),
		  ("sec", tr("FE_CRIT", "Critical Posture (80 or more)", "Postura crítica (80 ou mais)")),
		  (T_MULTI, tr("FE_CSOUND", "Unstable saber and heartbeat", "Sabre instável e batida grave"), dict(cvar="rs_critSound", cvarFloatList=on_off),
		   tr("FE_CSOUND_D", "Your saber hums unevenly and a low beat speeds up as the break gets closer. Only you hear it.",
			  "O seu sabre zumbe instável e uma batida grave acelera conforme a quebra se aproxima. Só você ouve.")),
		  (T_MULTI, tr("FE_CBAR", "Posture bar flickers", "Barra de Postura treme"), dict(cvar="rs_critBar", cvarFloatList=on_off),
		   tr("FE_CBAR_D", "The Posture bar distorts slightly from 80 on.", "A barra de Postura distorce de leve a partir de 80.")),
		  ("sec", tr("FE_PERF", "Perfect block", "Bloqueio perfeito")),
		  (T_MULTI, tr("FE_RING", "Counter-attack ring", "Anel do contra-ataque"), dict(cvar="rs_perfectRing", cvarFloatList=on_off),
		   tr("FE_RING_D", "A ring closes around the crosshair for as long as your counter-attack deals extra damage.",
			  "Um anel se fecha em volta da mira enquanto o seu contra-ataque causa dano a mais.")),
		  (T_MULTI, tr("FE_BLADE", "Blade turns white", "Lâmina fica branca"), dict(cvar="rs_perfectBlade", cvarFloatList=on_off),
		   tr("FE_BLADE_D", "The blade of whoever made the perfect block goes white for an instant. Not with the Classic (JKA) blade.",
			  "A lâmina de quem fez o perfeito fica branca por um instante. Não vale na lâmina Clássica (JKA).")),
		  (T_MULTI, tr("FE_TONE", "Rising tone", "Tom que sobe"), dict(cvar="rs_perfectTone", cvarFloatList=on_off),
		   tr("FE_TONE_D", "Each perfect block in a row sounds one note higher.", "Cada perfeito seguido soa uma nota mais alto."))]


def fx_rows():
	on_off = YES_NO
	return [("sec", tr("FX_BLADE", "Saber blade", "Lâmina do sabre")),
		  (T_MULTI, tr("FX_TRAIL", "Trail", "Rastro"), dict(cvar="rs_trail", cvarFloatList=trail_styles()),
		   tr("FX_TRAIL_D", "Resolve: a wide, soft fan with a glowing edge. Precise: short and sharp, the blade itself stretched along the swing, like SFX Sabers. Classic: the original JKA blade and trail.",
			  "Resolve: leque largo e suave, com a borda acesa. Preciso: curto e nítido, a própria lâmina esticada pelo golpe, como no SFX Sabers. Clássico: lâmina e rastro originais do JKA.")),
		  (T_SLIDER, tr("FX_TIME", "Trail length", "Duração do rastro"), dict(cvarFloat=("rs_trailTime", 18, 8, 60), rsUnit="ms", cvarTest="rs_trail", hideCvar=["3"]),
		   tr("FX_TIME_D", "How long the blade stays lit behind the swing.", "Quanto tempo a lâmina fica acesa atrás do golpe.")),
		  (T_SLIDER, tr("FX_GLOW", "Glow", "Brilho"), dict(cvarFloat=("rs_bladeGlow", 1, 0.4, 2)),
		   tr("FX_GLOW_D", "Size of the colored glow around the blade.", "Tamanho do brilho colorido em volta da lâmina.")),
		  (T_SLIDER, tr("FX_CORE", "Core", "Núcleo"), dict(cvarFloat=("rs_bladeCore", 1, 0.5, 2)),
		   tr("FX_CORE_D", "Thickness of the white core.", "Grossura do núcleo branco.")),
		  (T_MULTI, tr("FX_LIGHTS", "Sabers that light the scene", "Sabres que iluminam o cenário"), dict(cvar="rs_saberLights",
			cvarFloatList=[(tr("FX_L4", "The 4 nearest", "Os 4 mais próximos"), 4), (tr("FX_L8", "The 8 nearest", "Os 8 mais próximos"), 8), (tr("FX_L16", "The 16 nearest", "Os 16 mais próximos"), 16), (tr("FX_L0", "All", "Todos"), 0)]),
		   tr("FX_LIGHTS_D", "Only the light on walls and floor; the blades always glow. With many sabers on screen, fewer lights give more FPS.",
			  "Só a luz nas paredes e no chão; as lâminas brilham sempre. Com muitos sabres na tela, menos luzes dão mais FPS.")),
		  ("sec", tr("FX_DEATH", "Death", "Morte")),
		  (T_MULTI, tr("FX_DISM", "Dismemberment", "Desmembramento"), dict(cvar="rs_dismemberView",
			cvarFloatList=[(tr("DISM_FULL", "Full", "Completo"), 2), (tr("DISM_LIMBS", "Limbs only", "Só membros"), 1), (tr("OFF", "Off", "Desligado"), 0)],
			action=[SND, "uiScript rs_dismember"]),
		   tr("FX_DISM_D", "Full: head and torso too. No blood, the cut glows and cools down. In your own game it also sets the server rule; on other servers it only changes what you see.",
			  "Completo: também cabeça e tronco. Sem sangue, o corte brilha e esfria. No seu próprio jogo vale também como regra do servidor; nos outros, muda só o que você vê.")),
		  (T_MULTI, tr("FX_RAG", "Ragdoll", "Ragdoll"), dict(cvar="rs_ragdoll", cvarFloatList=on_off),
		   tr("FX_RAG_D", "The body goes limp on death and is thrown by the blow. Human characters only. Bodies never block anyone.",
			  "O corpo fica solto na morte e é jogado pelo golpe. Só em personagens humanos. O corpo nunca bloqueia ninguém.")),
		  (T_SLIDER, tr("FX_PUSH", "Ragdoll push", "Empurrão no corpo"), dict(cvarFloat=("rs_ragdollPush", 1, 0, 2.5)),
		   tr("FX_PUSH_D", "How hard the blow throws the limbs of the body.", "Com que força o golpe joga os membros do corpo.")),
		  ("sec", tr("FX_HOLSTER", "Holster", "Coldre")),
		  (T_MULTI, tr("FX_HOLS", "Holstered saber", "Sabre guardado à mostra"), dict(cvar="rs_holster", cvarFloatList=on_off),
		   tr("FX_HOLS_D", "When the saber is not in your hand, the hilt hangs on the belt. Two sabers: one on each side. It falls with the body on death.",
			  "Com o sabre fora da mão, o cabo fica no cinto. Dois sabres: um de cada lado. Na morte, cai junto com o corpo.")),
		  (T_MULTI, tr("FX_HAUTO", "Put away by itself", "Guardar sozinho"), dict(cvar="rs_holsterAuto",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("HA_1", "After 1.5 s", "Após 1,5 s"), 1.5), (tr("HA_3", "After 3 s", "Após 3 s"), 3), (tr("HA_6", "After 6 s", "Após 6 s"), 6)],
			cvarTest="rs_holster", hideCvar=["0"]),
		   tr("FX_HAUTO_D", "With the blade off, the hilt goes to the belt after a while. Attacking or igniting brings it back at once, exactly as fast as before.",
			  "Com a lâmina apagada, o cabo vai sozinho para o cinto depois de um tempo. Atacar ou acender traz de volta na hora, tão rápido quanto antes.")),
		  (T_MULTI, tr("FX_HHOLD", "Hold saber key", "Segurar a tecla do sabre"), dict(cvar="rs_holsterHold",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("HH_25", "0.25 s", "0,25 s"), 250), (tr("HH_40", "0.4 s", "0,4 s"), 400), (tr("HH_60", "0.6 s", "0,6 s"), 600)]),
		   tr("FX_HHOLD_D", "Holding the saber key puts the saber away and frees your hands: attack punches, alternate attack kicks; tapping the key or blocking draws. Mid-swing the key is still the feint.",
			  "Segurar a tecla do sabre guarda o cabo e deixa as mãos livres: ataque dá socos, ataque alternativo chuta; tocar a tecla ou bloquear saca. No golpe, ela continua sendo a finta.")),
		  (T_MULTI, tr("FX_STAFFPOS", "Staff goes on", "Lugar do bastão"), dict(cvar="rs_holsterStaff",
			cvarFloatList=[(tr("HOLS_BACK", "Back", "Costas"), 0), (tr("HOLS_BELT", "Belt", "Cintura"), 1)]),
		   tr("FX_STAFFPOS_D", "Where the staff hilt rests while it is put away.", "Onde fica o cabo do bastão enquanto está guardado."))]


def resolve_menu():
	m = Menu("resolve", True, "Menu do Resolve (F7 ou /rs_menu)")
	esc = ["uiScript rs_close"]
	m.onClose = ["uiScript saveControls"]
	m.onESC = [ESC] + esc
	background(m, False)
	title(m, "Resolve", esc)
	cats = [(tr("RG_COMBAT", "Combat", "Combate"), [("rules", tr("RC_RULES", "Rules", "Regras"), None), ("combat", tr("RC_COMBAT", "Combat", "Combate"), None),
													("feel", tr("RC_FEEL", "Guard and Posture", "Guarda e Postura"), None), ("guns", tr("RC_GUNS", "Firearms", "Armas de fogo"), None),
													("pistol", "Saber & Blaster Pistol", None)]),
			(tr("RG_SCREEN", "Screen", "Tela"), [("hud", "HUD", None), ("crosshair", tr("RC_CROSS", "Crosshair", "Mira"), None), ("fx", tr("RC_FX", "Effects", "Efeitos"), None),
												  ("camera", tr("IG_CAMERA", "Camera", "Câmera"), None)]),
			(tr("CG_GAME", "Match", "Partida"), [("duel", tr("RC_DUEL", "Duels", "Duelos"), None), ("arena", tr("RC_ARENA", "Arena", "Arena"), None)]),
			(tr("RG_SYSTEM", "System", "Sistema"), [("keys", tr("C_KEYS", "Keys", "Teclas"), None), ("screen", tr("C_VIDEO", "Video", "Vídeo"), None),
														("server", tr("SV_TITLE", "Server", "Servidor"), dict(action=[SND, "close resolve", "open rsserver"], cvarTest="ui_rsConn", showCvar=["1"]))])]
	groups = ["rs_" + c for _, items in cats for c, _, own in items if own is None]

	def show(cat):
		return ["hide " + g for g in groups] + ["show rs_" + cat]
	nav(m, cats, show, lambda c: "rs_" + c)

	# regras: presets, bots e os valores de agora
	g = dict(group="rs_rules", visible=0)
	section(m, CX, 190, CW, tr("RS_PRESETS", "Rule presets", "Presets de regras"), **g)
	cards = [("treino", tr("PRESET_TRAIN", "Training", "Treino"), tr("PRESET_TRAIN_S", "perfect in 250 ms", "perfeito em 250 ms"), 1,
			  tr("PRESET_TRAIN_D", "Bigger perfect window, Posture recovers faster, Apprentice bots and the training display on.",
				 "Janela do perfeito maior, Postura recupera mais rápido, bots Aprendiz e o modo treino ligado.")),
			 ("padrao", tr("PRESET_STD", "Standard", "Padrão"), tr("PRESET_STD_S", "perfect in 150 ms", "perfeito em 150 ms"), 2,
			  tr("PRESET_STD_D", "The rules as designed.", "As regras como foram pensadas.")),
			 ("hardcore", tr("PRESET_HARD", "Hardcore", "Hardcore"), tr("PRESET_HARD_S", "perfect in 100 ms", "perfeito em 100 ms"), 3,
			  tr("PRESET_HARD_D", "Smaller perfect window, slow Posture recovery, stronger decisive blow and Master bots.",
				 "Janela do perfeito menor, Postura recupera devagar, golpe decisivo mais forte e bots Mestre."))]
	for i, (key, label, sub, val, desc) in enumerate(cards):
		m.add(name="card_" + key, type=T_BUTTON, style=CARD, r=(CX + i * 297, 228, 286, 88), text=label, rsSub=sub, rsSel=("ui_rsPreset", str(val)), descText=desc,
			  action=[SND, "uiScript rs_preset %d" % val], **g)
	section(m, CX, 350, CW, tr("RS_BOTS", "Bot difficulty", "Dificuldade dos bots"), **g)
	segments(m, CX, 388, CW, [(str(v), lab, dict(rsSel=("rs_botSkill", str(v)), action=[SND, "setcvar rs_botSkill %d" % v],
							   descText=tr("BOTS_D", "How bots fight: block timing, spacing, feints. The /addbot level picks it per bot (5 = Grand Master).",
										   "Como os bots lutam: tempo do bloqueio, distância, fintas. O nível do /addbot escolhe por bot (5 = Grão-Mestre).")))
							  for lab, v in ((tr("BOTS_ADDBOT", "/addbot level", "nível do /addbot"), 0), ("@RS_BOTS_1", 1), ("@RS_BOTS_2", 2), ("@RS_BOTS_3", 3), ("@RS_BOTS_4", 4))],
			 group="rs_rules", weights=[1.35, 1, 1, 1, 1.1], prefix="bots")
	rows(m, CX, 470, CW, [("sec", tr("RS_NOW", "Current values", "Valores atuais")),
						  kv(tr("ST_PERFECT", "Perfect block", "Bloqueio perfeito"), "rs_pbWindow", "ms"),
						  kv(tr("SI_NORMAL", "Normal block up to", "Bloqueio normal até"), "rs_blockNormalMax", "ms"),
						  kv(tr("SI_DECAY", "Posture recovery", "Recuperação da Postura"), "rs_postureDecay", tr("PERSEC", "per second", "por segundo")),
						  kv(tr("SI_BREAK", "Broken guard", "Postura quebrada"), "rs_breakTime", "ms"),
						  kv(tr("KV_DECISIVE", "Decisive blow", "Golpe decisivo"), "rs_breakDamageBonus", "%"),
						  ("text", tr("RS_RULES_NOTE", "Rules apply to the whole server. In your own game they change right away; type /rs_info in the console for every value.",
									  "As regras valem para o servidor inteiro. No seu jogo, mudam na hora; digite /rs_info no console para ver todos os valores."), 60)],
		 rh=44, group="rs_rules")

	combat = combat_rows()
	cutat = [i for i, it in enumerate(combat) if it[0] == "sec"][-1]	# quebra e recuperação ficam com a Postura
	rows(m, CX, 190, CW, combat[:cutat], group="rs_combat", prefix="combat")
	rows(m, CX, 190, CW, combat[cutat:] + feel_rows(), group="rs_feel", prefix="feel")
	rows(m, CX, 190, CW, gun_rows(), group="rs_guns", prefix="guns")
	rows(m, CX, 190, CW, pistol_rows(), group="rs_pistol", prefix="pistol")
	rows(m, CX, 190, CW, hud_rows(), group="rs_hud", prefix="hud")
	# mira
	section(m, CX, 190, CW, tr("RC_CROSS", "Crosshair", "Mira"), group="rs_crosshair", visible=0)
	m.add(name="crosslist", group="rs_crosshair", type=T_LISTBOX, style=IMAGELIST, r=(CX - 4, 222, CW + 8, 198), visible=0, feeder=0x60, elementwidth=98.6, elementheight=99, elementtype=1,
		  text=tr("RC_CROSS", "Crosshair", "Mira"), cvar="rs_crosshair",
		  descText=tr("X_LIST_D", "The first hides it, the second is the Resolve crosshair. Your own images: PNG or TGA in resolve/gfx/crosshairs. Crosshair mods (.pk3) also show up here.",
					  "A primeira esconde, a segunda é a do Resolve. Suas imagens: PNG ou TGA em resolve/gfx/crosshairs. Mods de mira (.pk3) também aparecem aqui."), action=[SND])
	rows(m, CX, 440, CW, cross_rows(), group="rs_crosshair", prefix="cross")
	# efeitos: o rastro preciso tem a sua própria duração, na mesma linha
	fx = []
	for it in fx_rows():
		fx.append(it)
		if it[0] != "sec" and it[1] == "@RS_FX_TIME":
			fx.append((it[0], it[1], dict(cvarFloat=("rs_trailTimeSharp", 10, 3, 40), rsUnit="ms", cvarTest="rs_trail", showCvar=["3"]), it[3]))
	fx.append(("text", tr("FX_NOTE", "Blade color, including your own RGB color: Character > Saber.", "Cor da lâmina, inclusive a cor livre em RGB: Personagem > Sabre."), 28))
	rows(m, CX, 190, CW, fx, group="rs_fx", rh=46, gap=22, prefix="fx")
	# câmera
	section(m, CX, 190, CW, tr("IG_CAMERA", "Camera", "Câmera"), group="rs_camera", visible=0)
	end = camera_block(m, CX, 228, CW, group="rs_camera")
	b = ghost(m, "cam_reset", tr("CAM_RESET", "Reset", "Restaurar"), CAM_RESET, CX, end + 24, group="rs_camera", visible=0)
	text(m, b + 24, end + 22, 640, 60, tr("CAM_NOTE", "In game, Esc > Camera shows these settings with the game in view. Photo mode: F8.",
										  "No jogo, Esc > Câmera mostra estes ajustes com o jogo à vista. Photo mode: F8."), size=18, color=INK + "0.72", autowrapped=True, group="rs_camera", visible=0)
	# partida
	rows(m, CX, 190, CW, duel_rows(), group="rs_duel", prefix="duel")
	rows(m, CX, 190, CW, arena_rows(), group="rs_arena", prefix="arenax")
	# sistema
	section(m, CX, 190, CW, tr("C_KEYS", "Keys", "Teclas"), group="rs_keys", visible=0)
	key_rows(m, "rs_keys", 220, bind_rows()[-1][2], 880, defaults=True)
	scr = [("sharp", tr("T_SHARP", "Sharpest image", "Imagem mais nítida"), "rs_tela nitida",
			tr("T_SHARP_D", "Full textures, trilinear and anisotropic filter, 4x antialiasing. Restarts the video.", "Texturas no máximo, filtro trilinear e anisotrópico, antisserrilhado 4x. Reinicia o vídeo.")),
		   ("info", tr("T_INFO", "Show screen info", "Ver informações da tela"), "rs_tela info",
			tr("T_INFO_D", "Prints the real size the game draws at in the console.", "Mostra no console o tamanho real em que o jogo desenha."))]
	rows(m, CX, 190, CW, video_rows() + [dict(kind="button", name="scr_" + k, text=l, descText=d, action=[SND, 'exec "%s"' % c]) for k, l, c, d in scr], group="rs_screen")
	m.add(name="rs_apply", group="rs_screen", type=T_BUTTON, style=PRIMARY, r=(1554, 896, 270, 58), visible=0, text=tr("APPLY", "Apply", "Aplicar"), descText="@RS_APPLY_D", action=[SND, 'exec "vid_restart"'])
	detail(m)
	hints(m, tr("HINTS_RESOLVE", "UP DOWN:choose|LEFT RIGHT:change|Esc:back", "UP DOWN:escolher|LEFT RIGHT:mudar|Esc:voltar"))
	m.onOpen = ["uiScript loadControls", "uiScript rs_displayGet"] + show("rules")
	return m


# ------------------------------------------------------------------ diálogos
def dialog(name, head, body, buttons, esc, live, comment):
	"""buttons: [(rótulo, estilo, comandos, cor)], o último é o principal"""
	m = Menu(name, not live, comment)
	if live:
		m.props.append("outOfBoundsClick")
	m.onESC = [ESC] + esc
	background(m, live, "popup")
	x, y, w = 660, 416, 600
	panel(m, x, y, w, 236, head, color=RED)
	text(m, x + 28, y + 72, w - 56, 60, body, autowrapped=True, name="dbody")
	bx = x + w - 28
	for i, (lab, style, cmds, color) in enumerate(reversed(buttons)):
		bw = 220 if style == PRIMARY else round(label_w(lab, "inter-latin-600-normal.ttf", 19) + 60)
		bx -= bw
		m.add(name="btn_%d" % i, type=T_BUTTON, style=style, r=(bx, y + 150, bw, 58), text=lab, rsColor=color, action=[SND] + cmds)
		bx -= 10
	return m


# ------------------------------------------------------------------ servidor (1.3.4): conta, jogadores, punições, partida, contas
def server_menu():
	m = Menu("rsserver", False, "Servidor: conta, jogadores, punicoes, denuncias, partida, contas e ajustes (1.3.4)")
	esc = ["uiScript rs_close"]
	m.onOpen = ["uiScript loadArenas", "uiScript resetmaplist", "uiScript rs_sv open"]	# quem administra começa pelos jogadores
	m.onESC = [ESC] + esc
	background(m, True)
	title(m, tr("SV_TITLE", "Server", "Servidor"), esc)
	pages = [("acc", tr("SV_ACC", "My account", "Minha conta"), None), ("players", tr("SV_PLAYERS", "Players", "Jogadores"), None),
			 ("pen", tr("SV_PEN", "Penalties", "Punições"), 1), ("rep", tr("SV_REP", "Reports", "Denúncias"), 1), ("match", tr("SV_MATCH", "Match", "Partida"), 2),
			 ("accs", tr("SV_ACCS", "Accounts", "Contas"), 3), ("set", tr("SV_SET", "Server settings", "Ajustes do servidor"), 3)]
	groups = ["sv_" + p for p, _, _ in pages]

	def lvl(n):	# só para quem tem este nível ou mais
		return dict(cvarTest="ui_rsLevel", showCvar=[str(i) for i in range(n, 5)]) if n else {}
	nav(m, [(tr("SV_TITLE", "Server", "Servidor"), [(p, lab, dict(rsGroupSel="sv_" + p, action=[SND] + ["hide " + g for g in groups] + ["show sv_" + p], **lvl(n))) for p, lab, n in pages])], None, None)

	def sv(act):
		return [SND, "uiScript rs_sv %s" % act]

	def buttons(group, x, y, w, per, items, h=42):
		"""grade de botões: (nome, rótulo, ação, descrição, nível, cor)"""
		bw = (w + 8) / per
		for i, (nm, lab, act, desc, n, color) in enumerate(items):
			m.add(name="%s_%s" % (group, nm), group=group, visible=0, type=T_BUTTON, style=GHOST, r=(round(x + (i % per) * bw, 1), y + i // per * (h + 6), round(bw - 8, 1), h),
				  text=lab, descText=desc, action=sv(act) if isinstance(act, str) else [SND] + act, rsColor=color, **lvl(n))
		return y + ((len(items) + per - 1) // per) * (h + 6)

	# ---- minha conta
	g = dict(group="sv_acc", visible=0)
	out, on, host = (dict(cvarTest="ui_rsLogged", showCvar=[v]) for v in "012")
	levels = [(tr("SV_L0", "Player", "Jogador"), 0), (tr("SV_L1", "Moderator", "Moderador"), 1), (tr("SV_L2", "Admin", "Admin"), 2), (tr("SV_L3", "Owner", "Dono"), 3), ("@RS_SV_L3", 4)]
	end = rows(m, CX, 190, CW, [("sec", tr("SV_YOU", "You on this server", "Você neste servidor")),
								dict(type=T_MULTI, style=KV, text=tr("SV_LEVEL", "Level", "Nível"), cvar="ui_rsLevel", cvarFloatList=levels, decoration=True)], group="sv_acc")
	y = end
	m.add(style=KV, r=(CX + 20, y, CW - 40, RH), text=tr("SV_ACCOUNT", "Account", "Conta"), cvar="ui_rsAccount", decoration=True, **on, **g)
	text(m, CX + 20, y + 14, CW - 40, 60, tr("SV_HOST_N", "This is your own game: you are the owner, with no account needed. Accounts you create here also work when you host again.",
											  "Esta partida é sua: você já é o dono, sem precisar de conta. As contas criadas aqui valem também quando você hospedar de novo."), size=19, color=INK + "0.8", autowrapped=True, **host, **g)
	y += 74
	section(m, CX, y, CW, tr("SV_SIGNIN", "Sign in", "Entrar"), **out, **g)
	name_d = tr("SV_NAME_D", "The name of your account on this server: 2 to 20 letters, digits, - or _. It is not your player name.",
				"O nome da sua conta neste servidor: 2 a 20 letras, números, - ou _. Não é o seu nome de jogador.")
	pass_d = tr("SV_PASS_D", "6 or more characters. It never leaves this computer: the server only receives a proof that you know it.",
				"6 letras ou mais. Ela não sai deste computador: o servidor só recebe uma prova de que você a conhece.")
	field = dict(type=T_EDIT, style=ROW, action=[SND])
	fy = y + 26
	m.add(name="acc_name", r=(CX, fy, CW, RH), text=tr("SV_ACCOUNT", "Account", "Conta"), cvar="ui_rsAccName", maxChars=20, maxPaintChars=26, descText=name_d, **field, **out, **g)
	m.add(name="acc_pass", r=(CX, fy + RH, CW, RH), text=tr("SV_PASS", "Password", "Senha"), cvar="ui_rsAccPassword", maxChars=40, maxPaintChars=26, descText=pass_d, **field, **out, **g)
	m.add(name="acc_rem", type=T_YESNO, style=ROW, r=(CX, fy + 2 * RH, CW, RH), text=tr("SV_REMEMBER", "Remember on this computer", "Lembrar neste computador"), cvar="ui_rsRemember",
		  descText=tr("SV_REMEMBER_D", "You are signed in by yourself the next time you join this server. Turn it off on a shared computer.", "Você entra sozinho na próxima vez que vier a este servidor. Desligue num computador que outros usam."), action=[SND], **out, **g)
	primary(m, "acc_login", tr("SV_SIGNIN", "Sign in", "Entrar"), sv("login"), CX + CW - 270, fy + 3 * RH + 16, **out, **g)
	y = fy + 3 * RH + 16 + 58 + 34
	section(m, CX, y, CW, tr("SV_HAVECODE", "I have a code", "Tenho um código"), **out, **g)
	m.add(name="acc_code", r=(CX, y + 26, CW, RH), text=tr("SV_CODE", "Code", "Código"), cvar="ui_rsAccCode", maxChars=12, maxPaintChars=16,
		  descText=tr("SV_CODE_D", "The code that the owner sent you, or the one shown in the server window when it has no owner yet. Fill in account and password above with the ones you want.",
					  "O código que o dono mandou, ou o que a janela do servidor mostra quando ele ainda não tem dono. Escreva acima a conta e a senha que você quer usar."), **field, **out, **g)
	primary(m, "acc_create", tr("SV_CREATE", "Create account", "Criar conta"), sv("code"), CX + CW - 270, y + 26 + RH + 16, **out, **g)
	y = end + 74
	section(m, CX, y, CW, tr("SV_CHANGE", "Change password", "Trocar a senha"), **on, **g)
	m.add(name="acc_new", r=(CX, y + 26, CW, RH), text=tr("SV_NEWPASS", "New password", "Senha nova"), cvar="ui_rsAccPassword", maxChars=40, maxPaintChars=26, descText=pass_d, **field, **on, **g)
	ghost(m, "acc_passwd", tr("SV_CHANGE", "Change password", "Trocar a senha"), sv("passwd"), CX, y + 26 + RH + 16, **on, **g)
	ghost(m, "acc_logout", tr("SV_SIGNOUT", "Sign out", "Sair da conta"), sv("logout"), CX, y + 26 + RH + 16 + 70, rsColor=RED,
		  descText=tr("SV_SIGNOUT_D", "Also forgets the account on this computer.", "Também esquece a conta neste computador."), **on, **g)
	y += 26 + RH + 16 + 70 + 58 + 30
	section(m, CX, y, CW, tr("SV_ME_H", "While you play", "Enquanto você joga"), **lvl(2), **g)
	segments(m, CX, y + 26, CW, [
		("god", tr("SV_GOD", "Invincible", "Invencível"), dict(rsSel=("ui_rsGod", "1"), action=[SND, 'exec "rs_admin god"'],
			descText=tr("SV_GOD_D", "No hit takes health from you. It does not count in duels. Again to turn it off.", "Nenhum golpe tira a sua vida. Em duelo, não vale. De novo desliga."))),
		("vanish", tr("SV_VANISH", "Invisible", "Invisível"), dict(rsSel=("ui_rsVanish", "1"), action=[SND, 'exec "rs_admin vanish"'],
			descText=tr("SV_VANISH_D", "Only moderators, admins and owners see you. You pass through everyone, and nobody hits anybody. Your name stays on the scoreboard. Again to turn it off.",
				"Só moderadores, admins e donos veem você. Você atravessa todos, e ninguém acerta ninguém. Seu nome continua no placar. De novo desliga.")))], h=46, group="sv_acc", prefix="me", **lvl(2))

	# ---- jogadores
	g = dict(group="sv_players", visible=0)
	section(m, CX, 190, CW, tr("SV_PLAYERS", "Players", "Jogadores"), **g)
	m.add(name="sv_plist", type=T_LISTBOX, style=LIST, r=(CX, 214, CW, 40 * 8), feeder=0x61, elementwidth=120, elementheight=40, elementtype=0, columns="4 0 40 64  54 330 64  400 130 64  546 300 64",
		  rsSub=tr("SV_WAIT", "Waiting for the server.", "Esperando o servidor."), action=[SND], **g)
	y = 214 + 320 + 16
	section(m, CX, y, CW, tr("SV_FOR", "For how long, and why", "Por quanto tempo, e por quê"), **lvl(1), **g)
	section(m, CX, y + 40, CW, tr("SV_FOR0", "To report someone, say why", "Para denunciar, diga por quê"), cvarTest="ui_rsLevel", showCvar=["0"], **g)
	times = [("5m", "5 min"), ("10m", "10 min"), ("1h", "1 h"), ("1d", tr("SV_1D", "1 day", "1 dia")), ("7d", tr("SV_7D", "7 days", "7 dias")), ("30d", tr("SV_30D", "30 days", "30 dias")), ("0", tr("SV_EVER", "No end", "Sem prazo"))]
	segments(m, CX, y + 24, CW, [(k, lab, dict(rsSel=("ui_rsTime", k), action=[SND, 'setcvar ui_rsTime "%s"' % k])) for k, lab in times], h=38, group="sv_players", prefix="time", **lvl(1))
	m.add(name="sv_reason", r=(CX, y + 66, CW, RH - 3), text=tr("SV_REASON", "Reason or message", "Motivo ou mensagem"), cvar="ui_rsReason", maxChars=90, maxPaintChars=40,
		  descText=tr("SV_REASON_D", "Goes with the penalty, and everyone reads it. It is also the text of Warn and Report.", "Vai junto com a punição, e todos leem. É também o texto de Avisar e de Denunciar."), **field, **g)
	y += 66 + RH + 8
	me = [("ignore", tr("SV_B_IGN", "Block for me", "Bloquear para mim"), "ignore", tr("SV_B_IGN_D", "No chat and no duel challenges from this player, only for you. Again to undo.", "Sem chat e sem desafios de duelo desse jogador, só para você. De novo desfaz."), 0, None),
		  ("report", tr("SV_B_REP", "Report", "Denunciar"), "report", tr("SV_B_REP_D", "Sends the reason above to whoever manages the server.", "Manda o motivo escrito acima a quem administra o servidor."), 0, None)]
	mod = [("warn", tr("SV_B_WARN", "Warn", "Avisar"), "warn", tr("SV_B_WARN_D", "Shows the message above, large, on this player's screen only.", "Mostra a mensagem escrita acima, grande, só na tela desse jogador."), 1, None),
		   ("spec", tr("SV_B_SPEC", "To spectator", "Para espectador"), "spec", tr("SV_B_SPEC_D", "Takes the player out of the game, still on the server.", "Tira o jogador do jogo, sem sair do servidor."), 1, None),
		   ("mute", tr("SV_B_MUTE", "Mute", "Silenciar"), "mute", tr("SV_B_MUTE_D", "No chat for the time above. Pressing it on someone muted gives the chat back.", "Sem chat pelo tempo escolhido. Em quem já está silenciado, devolve o chat."), 1, None),
		   ("freeze", tr("SV_B_FRZ", "Freeze", "Congelar"), "freeze", tr("SV_B_FRZ_D", "Stuck in place, neither dealing nor taking damage. Again to release.", "Parado no lugar, sem causar nem levar dano. De novo solta."), 1, None),
		   ("noduel", tr("SV_B_DUEL", "No duels", "Proibir duelos"), "noduel", tr("SV_B_DUEL_D", "Can neither challenge nor accept duels for the time above, even after leaving and coming back. Again to allow.", "Não desafia nem aceita duelos pelo tempo escolhido, mesmo que saia e volte. De novo libera."), 1, None),
		   ("endduel", tr("SV_B_END", "End duel", "Encerrar duelo"), "endduel", tr("SV_B_END_D", "Ends the duel this player is in, with no winner.", "Termina o duelo em que esse jogador está, sem vencedor."), 1, None),
		   ("slap", tr("SV_B_SLAP", "Slap", "Tapa"), "slap", tr("SV_B_SLAP_D", "Knocks down, with no damage.", "Derruba, sem dano."), 1, None),
		   ("arena", tr("SV_B_ARENA", "To the Arena", "Para a Arena"), "arena", tr("SV_B_ARENA_D", "Moves the player to the Arena dimension.", "Leva o jogador para a dimensão Arena."), 1, None),
		   ("main", tr("SV_B_MAIN", "To the Main", "Para a Principal"), "main", tr("SV_B_MAIN_D", "Moves the player to the Main dimension.", "Leva o jogador para a dimensão Principal."), 1, None),
		   ("kick", tr("SV_B_KICK", "Kick", "Expulsar"), "kick", tr("SV_B_KICK_D", "Removes from the server. The player can come back.", "Tira do servidor. O jogador pode voltar."), 1, RED),
		   ("goto", tr("SV_B_GOTO", "Go to", "Ir até"), "goto", tr("SV_B_GOTO_D", "Takes you next to this player.", "Leva você para o lado desse jogador."), 2, None),
		   ("bring", tr("SV_B_BRING", "Bring", "Trazer"), "bring", tr("SV_B_BRING_D", "Brings this player next to you.", "Traz esse jogador para o seu lado."), 2, None),
		   ("ban", tr("SV_B_BAN", "Ban", "Banir"), "ban", tr("SV_B_BAN_D", "Cannot join the server for the time above.", "Não entra no servidor pelo tempo escolhido."), 2, RED),
		   ("imod", tr("SV_B_IMOD", "Make moderator", "Tornar moderador"), "mod", tr("SV_B_INV_D", "Sends an invite. The player creates an account and a password, which nobody else sees. If they already have an account, only the level changes.",
																				   "Manda um convite. O jogador cria a conta e a própria senha, que ninguém mais vê. Se já tem conta, só muda o nível."), 3, AMBER),
		   ("iadmin", tr("SV_B_IADM", "Make admin", "Tornar admin"), "admin", "@RS_SV_B_INV_D", 3, AMBER),
		   ("iowner", tr("SV_B_IOWN", "Make owner", "Tornar dono"), "owner", tr("SV_B_IOWN_D", "Another owner can do everything you can, including removing you. Invite only people you fully trust.",
																				"Outro dono pode tudo o que você pode, inclusive remover você. Convide só quem é de total confiança."), 3, AMBER)]
	y = buttons("sv_players", CX, y, CW, 4, me + mod[:-3], h=40)
	buttons("sv_players", CX, y, CW, 4, mod[-3:], h=40)	# numa fila só delas

	# ---- punições
	g = dict(group="sv_pen", visible=0)
	section(m, CX, 190, CW, tr("SV_PEN_H", "Active penalties", "Punições ativas"), **g)
	m.add(name="sv_blist", type=T_LISTBOX, style=LIST, r=(CX, 214, CW, 44 * 12), feeder=0x62, elementwidth=120, elementheight=44, elementtype=0,
		  columns="5 0 200 64  210 140 64  360 130 64  500 120 64  630 220 64", rsSub=tr("SV_PEN_0", "Nobody under a penalty.", "Ninguém com punição."), action=[SND], **g)
	buttons("sv_pen", CX, 214 + 44 * 12 + 20, CW, 3, [("lift", tr("SV_LIFT", "Lift penalty", "Retirar punição"), "pardon", tr("SV_LIFT_D", "The chosen one, right away, even if the player is not here. Only admins lift bans.", "A escolhida, na hora, mesmo que o jogador não esteja aqui. Banimento, só admin retira."), 1, None)], h=48)

	# ---- denúncias
	g = dict(group="sv_rep", visible=0)
	section(m, CX, 190, CW, tr("SV_REP_H", "Latest reports", "Últimas denúncias"), **g)
	m.add(name="sv_dlist", type=T_LISTBOX, style=LIST, r=(CX, 214, CW, 44 * 11), feeder=0x64, elementwidth=120, elementheight=44, elementtype=0,
		  columns="4 0 170 64  180 170 64  360 170 64  540 310 64", rsSub=tr("SV_REP_0", "No reports.", "Nenhuma denúncia."), action=[SND], **g)
	section(m, CX, 214 + 44 * 11 + 20, CW, tr("SV_REP_T", "Full text", "Texto completo"), **g)
	text(m, CX + 20, 214 + 44 * 11 + 48, CW - 40, 90, None, cvar="ui_rsRepText", autowrapped=True, **g)

	# ---- partida
	g = dict(group="sv_match", visible=0)
	lw, rx, rw = 400, CX + 424, CW - 424
	section(m, CX, 190, lw, tr("SB_C_MAP", "Map", "Mapa"), **g)
	m.add(name="sv_maplist", type=T_LISTBOX, style=LIST, r=(CX, 214, lw, 44 * 11), feeder=4, elementwidth=120, elementheight=44, elementtype=0, columns="1 0 360 64", action=[SND], **g)
	m.add(name="sv_mode", type=T_OWNERDRAW, ownerdraw=245, style=ROW, r=(CX, 214 + 44 * 11 + 10, lw, RH), text=tr("SB_C_MODE", "Mode", "Modo"), action=[SND], **g)
	primary(m, "sv_gomap", tr("SV_GOMAP", "Change map", "Trocar mapa"), sv("map"), CX, 214 + 44 * 11 + 10 + RH + 14, lw,
			descText=tr("SV_GOMAP_D", "Loads the chosen map in the chosen mode, right away and for everyone.", "Carrega o mapa escolhido no modo escolhido, na hora e para todos."), **g)
	section(m, rx, 190, rw, tr("SV_NOW_H", "Now", "Agora"), **g)
	yy = buttons("sv_match", rx, 216, rw, 2, [
		("restart", tr("SV_RESTART", "Restart the map", "Reiniciar o mapa"), ['exec "rs_admin restart"'], None, 2, None),
		("next", tr("SV_NEXT", "Next in the rotation", "Próximo da rotação"), ['exec "rs_admin next"'], tr("SV_NEXT_D", "The next map in rs_rotation.txt that fits the number of players.", "O próximo mapa de rs_rotation.txt que serve para o número de jogadores."), 2, None),
		("voteson", tr("SV_VON", "Allow votes", "Liberar votações"), ['exec "rs_admin votes on"'], None, 2, None),
		("votesoff", tr("SV_VOFF", "Turn votes off", "Desligar votações"), ['exec "rs_admin votes off"'], None, 2, None),
		("veto", tr("SV_VETO", "Cancel the open vote", "Cancelar a votação"), ['exec "rs_admin votes cancel"'], None, 2, None)])
	section(m, rx, yy + 14, rw, "Bots", **g)
	m.add(name="sv_botn", type=T_MULTI, style=ROW, r=(rx, yy + 38, rw, RH), text=tr("SV_BOTN", "How many", "Quantos"), cvar="ui_rsBotCount", cvarFloatList=[(str(n), n) for n in (1, 2, 3, 4, 6, 8)], action=[SND], **g)
	m.add(name="sv_botl", type=T_MULTI, style=ROW, r=(rx, yy + 38 + RH, rw, RH), text=tr("AB_SKILL", "Level", "Nível"), cvar="ui_rsBotLevel", cvarFloatList=[(str(n), n) for n in (1, 2, 3, 4, 5)], action=[SND], **g)
	yy = buttons("sv_match", rx, yy + 38 + 2 * RH + 12, rw, 2, [("addb", tr("SV_ADDB", "Add", "Colocar"), "bots", None, 2, None), ("kickb", tr("SV_KICKB", "Remove all bots", "Tirar todos os bots"), ['exec "rs_admin kickbots"'], None, 2, None)])
	section(m, rx, yy + 14, rw, tr("SV_RULES_H", "Rules in sight", "Regras à mostra"), **g)
	info_d = tr("SV_INFO_D", "Whether players can see the rules of this server, in F7, in /rs_info and in the server list. Only the owner changes them.",
				"Se os jogadores podem ver as regras deste servidor, no F7, no /rs_info e na lista de servidores. Só o dono as muda.")
	yy = buttons("sv_match", rx, yy + 40, rw, 2, [("infoon", tr("SV_ION", "Show to players", "Mostrar a todos"), ['exec "rs_admin info on"'], info_d, 2, None), ("infooff", tr("SV_IOFF", "Hide", "Esconder"), ['exec "rs_admin info off"'], info_d, 2, None)])
	section(m, rx, yy + 14, rw, tr("SV_SAY_H", "Notice for everyone", "Aviso para todos"), **g)
	m.add(name="sv_saytext", r=(rx, yy + 38, rw, RH), text=tr("SV_TEXT", "Text", "Texto"), cvar="ui_rsSay", maxChars=140, maxPaintChars=30, descText=tr("SV_SAY_D", "Shows up large on everyone's screen.", "Aparece grande na tela de todos."), **field, **g)
	buttons("sv_match", rx, yy + 38 + RH + 12, rw, 2, [("say", tr("SV_SEND", "Send", "Enviar"), "say", "@RS_SV_SAY_D", 2, None)])

	# ---- contas (dono)
	g = dict(group="sv_accs", visible=0)
	section(m, CX, 190, CW, tr("SV_ACCS_H", "Everyone with an account here", "Todos que têm conta aqui"), **g)
	m.add(name="sv_clist", type=T_LISTBOX, style=LIST, r=(CX, 214, CW, 44 * 7), feeder=0x63, elementwidth=120, elementheight=44, elementtype=0, columns="3 0 300 64  320 200 64  540 300 64", action=[SND], **g)
	y = 214 + 44 * 7 + 18
	section(m, CX, y, CW, tr("SV_CHOSEN", "The chosen account", "A conta escolhida"), **g)
	acc_d = tr("SV_ALV_D", "The level changes right away, even in the middle of a game.", "O nível muda na hora, mesmo no meio da partida.")
	y = buttons("sv_accs", CX, y + 26, CW, 3, [
		("amod", tr("SV_AMOD", "Level: moderator", "Nível: moderador"), "accmod", acc_d, 3, None), ("aadm", tr("SV_AADM", "Level: admin", "Nível: admin"), "accadmin", acc_d, 3, None),
		("aown", tr("SV_AOWN", "Level: owner", "Nível: dono"), "accowner", "@RS_SV_B_IOWN_D", 3, AMBER),
		("areset", tr("SV_ARESET", "Code for a new password", "Código para senha nova"), "accreset", tr("SV_ARESET_D", "For someone who forgot the password. Send them the code: it works once. Press again for another.", "Para quem esqueceu a senha. Mande o código à pessoa: vale uma vez. Aperte de novo para gerar outro."), 3, None),
		("aremove", tr("SV_AREMOVE", "Revoke access", "Revogar o acesso"), "accremove", tr("SV_AREMOVE_D", "Removes the account. Whoever is using it becomes a regular player at once. The last owner cannot be removed.",
			"Remove a conta. Quem estiver nela vira jogador comum na hora. O último dono não pode ser removido."), 3, RED)], h=46)
	section(m, CX, y + 18, CW, tr("SV_INV_H", "Invite someone who is not here", "Convidar quem não está aqui"), **g)
	code_d = tr("SV_GEN_D", "Creates a code to send by message. Whoever uses it creates an account of this level. It works once. Press again for another.", "Cria um código para mandar por mensagem. Quem o usar cria uma conta deste nível. Vale uma vez. Aperte de novo para gerar outro.")
	y = buttons("sv_accs", CX, y + 44, CW, 3, [
		("cmod", tr("SV_CMOD", "Code for moderator", "Código de moderador"), ['exec "rs_admin code mod"'], code_d, 3, None), ("cadm", tr("SV_CADM", "Code for admin", "Código de admin"), ['exec "rs_admin code admin"'], code_d, 3, None),
		("cown", tr("SV_COWN", "Code for owner", "Código de dono"), ['exec "rs_admin code owner"'], "@RS_SV_B_IOWN_D", 3, AMBER),
		("revoke", tr("SV_REVOKE", "Cancel unused codes", "Cancelar códigos não usados"), ['exec "rs_admin revoke"', 'setcvar ui_rsNewCode ""'], tr("SV_REVOKE_D", "Every invite and code that nobody has used yet stops working.", "Todo convite e código que ninguém usou ainda deixa de valer."), 3, None)], h=46)
	text(m, CX + 300, y - 50, CW - 300, 46, None, cvar="ui_rsNewCode", size=34, font=F_MONO, color=CYAN, textalign=1, cvarTest="ui_rsNewCode", hideCvar=[""], **g)

	# ---- ajustes (dono)
	on_off = YES_NO
	sets = [("sec", tr("SV_SET_H", "Who joins and who sees", "Quem entra e quem vê")),
			(T_MULTI, tr("SV_S_INFO", "Players see the rules", "Jogadores veem as regras"), dict(cvar="rs_infoPublic", cvarFloatList=on_off), info_d),
			(T_MULTI, tr("SV_S_MOD", "Without Resolve, or another version", "Sem o Resolve, ou outra versão"), dict(cvar="rs_needMod",
				cvarFloatList=[(tr("SV_S_M0", "Plays anyway", "Joga assim mesmo"), 0), (tr("SV_S_M1", "Only watches", "Só assiste"), 1), (tr("SV_S_M4", "Watch / stay out", "Assiste / não entra"), 2), (tr("SV_S_M3", "Stays out", "Não entra"), 3)]),
			 tr("SV_S_MOD_D", "Watch / stay out: another version of Resolve only watches, and whoever does not have it stays out. Without the right version, guards and Posture do not show up, and movement stutters.",
				"Assiste / não entra: outra versão do Resolve só assiste, e quem não o tem não entra. Sem a versão certa, a guarda e a Postura não aparecem, e o movimento treme.")),
			(T_EDIT, tr("SV_S_WEL", "Welcome message", "Boas-vindas"), dict(cvar="rs_welcome", maxChars=140, maxPaintChars=40), tr("SV_S_WEL_D", "Shows up large for whoever joins. Empty: nothing.", "Aparece grande para quem entra. Vazia: nada.")),
			(T_MULTI, tr("SV_S_IDLE", "Away players to spectator", "Ausentes para espectador"), dict(cvar="rs_idleSpec", cvarFloatList=[("@RS_OFF", 0)] + [("%d min" % n, n) for n in (2, 3, 5, 10, 15)]),
			 tr("SV_S_IDLE_D", "Time without touching anything.", "Tempo sem mexer em nada.")),
			("sec", tr("SV_SET_C", "Order", "Ordem")),
			(T_MULTI, tr("SV_S_SPAM", "Chat antispam", "Antispam do chat"), dict(cvar="rs_chatSpam", cvarFloatList=[("@RS_OFF", 0)] + [(tr("SV_S_SP%d" % n, "%d messages in 8 s" % n, "%d mensagens em 8 s" % n), n) for n in (3, 4, 5, 7, 10)]),
			 tr("SV_S_SPAM_D", "Whoever goes over it waits 10 s, then twice as long each time. Repeating the same line counts more. Moderators are exempt.", "Quem passa disso espera 10 s, e o dobro a cada vez. Repetir a mesma frase pesa mais. Moderadores ficam de fora.")),
			(T_MULTI, tr("SV_S_REP", "Player reports", "Denúncias de jogadores"), dict(cvar="rs_reports", cvarFloatList=on_off), tr("SV_S_REP_D", "/rs_report, or the Report button in the player list.", "/rs_report, ou o botão Denunciar na lista de jogadores.")),
			(T_MULTI, tr("SV_S_IP", "Bans also by IP address for", "Banir também pelo IP por"), dict(cvar="rs_banIpHours", cvarFloatList=[("1 h", 1), ("6 h", 6), ("24 h", 24), ("@RS_SV_7D", 168), (tr("SV_S_IPALL", "The whole ban", "Todo o banimento"), 0)]),
			 tr("SV_S_IP_D", "After that, only the game's own identifier counts: internet providers give the same address to many people, and a neighbor could be kept out.",
				"Depois, vale só o identificador do jogo: os provedores dão o mesmo endereço a muita gente, e um vizinho poderia ficar de fora.")),
			(T_MULTI, tr("SV_S_CODE", "Invites and codes last", "Convites e códigos valem"), dict(cvar="rs_codeDays", cvarFloatList=[(tr("SV_1D", "1 day", "1 dia"), 1), ("@RS_SV_7D", 7), ("@RS_SV_30D", 30), (tr("SV_S_CEVER", "Until used", "Até o uso"), 0)]),
			 tr("SV_S_CODE_D", "Each one works once. For another, use the Accounts page, or rs_admin code owner in the server window.", "Cada um vale uma vez. Para fazer outro, use a página Contas, ou rs_admin code owner na janela do servidor.")),
			("sec", tr("SB_C_MAP", "Map", "Mapa")),
			(T_MULTI, tr("SV_S_ROT", "Map rotation", "Rotação de mapas"), dict(cvar="rs_rotation", cvarFloatList=on_off), tr("SV_S_ROT_D", "At the end of a match, follows rs_rotation.txt, in the mod folder of a dedicated server, by number of players.", "No fim da partida, segue rs_rotation.txt, na pasta do mod de um servidor dedicado, conforme o número de jogadores."))]
	end = rows(m, CX, 190, CW, sets, group="sv_set", prefix="svset")
	ghost(m, "sv_rules", tr("SV_TORULES", "Combat rules", "Regras de combate"), [SND, "close rsserver", "open resolve"], CX, end + 24, group="sv_set", visible=0,
		  descText=tr("SV_TORULES_D", "The same pages as in your own game. Here they change this server.", "As mesmas páginas da sua própria partida. Aqui elas mudam este servidor."))

	detail(m)
	hints(m, "@RS_HINTS_INGAME_SV")
	return m


# ------------------------------------------------------------------ servidores
def servers_menu():
	m = Menu("joinserver", True, "Servidores: lista, filtros e o cartão do servidor escolhido")
	m.props = ["outOfBoundsClick"]
	m.onOpen = ["uiScript UpdateFilter"]
	esc = [ESC, "uiScript closeJoin", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, tr("NAV_SERVERS", "Servers", "Servidores"), esc[1:], unit="servers")
	# filtros
	x = L
	for nm, od, w, d in (("netsource", 220, 170, tr("SB_SOURCE_D", "Internet, your local network or your favorites.", "Internet, sua rede local ou seus favoritos.")),
						 ("netfilter", 222, 206, tr("SB_FILTER_D", "Show only servers running this game or mod.", "Mostra só servidores com este jogo ou mod.")),
						 ("gametypefilter", 253, 230, tr("SB_MODE_D", "Show only one game mode.", "Mostra só um modo de jogo."))):
		m.add(name=nm, type=T_OWNERDRAW, ownerdraw=od, style=DROP, r=(x, 160, w, 48), descText=d, action=[SND])
		x += w + 8
	for nm, cv, lab in (("viewEmpty", "ui_browserShowEmpty", tr("SB_EMPTY", "Empty", "Vazios")), ("viewFull", "ui_browserShowFull", tr("SB_FULL", "Full", "Cheios"))):
		m.add(name=nm, type=T_YESNO, style=ROW, r=(x, 162, 176, 44), cvar=cv, text=lab, rsUnit="bare", action=[SND, "uiScript RefreshFilter"])
		x += 176
	w = 122
	ghost(m, "newlist", tr("SB_NEWLIST", "New list", "Nova lista"), [SND, "uiScript RefreshServers"], 1336 - w, 160, w)
	ghost(m, "refresh", tr("SB_REFRESH", "Refresh", "Atualizar"), [SND, "uiScript RefreshFilter"], 1336 - 2 * w - 4, 160, w)
	# cabeçalhos que ordenam e a lista; largura negativa: alinhado à direita
	cols = [(0, 440), (456, 320), (796, -100), (934, 200), (1100, -104)]
	heads = [tr("SB_C_SERVER", "Server", "Servidor"), tr("SB_C_MAP", "Map", "Mapa"), tr("SB_C_PLAYERS", "Players", "Jogadores"), tr("SB_C_MODE", "Mode", "Modo"), "Ping"]
	for i, ((p, w), h) in enumerate(zip(cols, heads)):
		pad = 40 if w < 0 else 0
		m.add(name="col_%d" % i, type=T_BUTTON, style=COLHEAD, r=(L + 18 + p - pad, 246, abs(w) + pad, 28), text=h, textalign=2 if w < 0 else 0, rsSel=("", str(i)),
			  action=[SND, "uiScript ServerSort %d" % i])
	m.add(name="serverlist", type=T_LISTBOX, style=LIST, r=(L, 280, 1240, 46 * 13), feeder=2, elementwidth=120, elementheight=46, elementtype=0,
		  columns="5 " + "  ".join("%d %d 64" % c for c in cols), rsSub=tr("SB_EMPTYLIST", "No servers here yet. Press Refresh or get a new list.", "Nenhum servidor ainda. Atualize ou pegue uma lista nova."),
		  doubleClick=["uiScript checkpassword"])
	# ações
	x = L
	for nm, label, act, flag in (
			("addFavorite", tr("SB_ADDFAV", "Add favorite", "Favoritar"), ["uiScript addFavorite"], 0x1000),
			("delfavorite", tr("SB_DELFAV", "Remove favorite", "Desfavoritar"), ["uiScript DeleteFavorite", "uiScript UpdateFilter"], 0x4),
			("createFavoriteText", tr("SB_NEWFAV", "New favorite", "Novo favorito"), ["open createfavorite_popmenu"], None),
			("serverinfoText", tr("SB_INFO", "Info", "Info"), ["open serverinfo_popmenu"], None),
			("findplayerText", tr("SB_FIND", "Find player", "Achar jogador"), ["open findplayer_popmenu"], None),
			("passwordText", tr("SB_PASSWORD", "Password", "Senha"), ["open password_popmenu"], None)):
		w = 178 if flag else None
		nx = ghost(m, nm, label, [SND] + act, x, 906, w, ownerdrawFlag=flag)
		if nm != "addFavorite":	# favoritar e desfavoritar ocupam o mesmo lugar
			x = nx
	m.add(name="mark", style=DIAMOND, r=(1168, 923, 14, 14), forecolor=CYAN, decoration=True)
	text(m, 1190, 918, 150, 24, tr("SB_USES", "uses Resolve", "usa o Resolve"), size=18, color=INK + "0.75")
	m.add(name="card", style=BROWSERINFO, r=(DX, 160, DW, 700), decoration=True,
		  rsSub=tr("SB_PICK", "Pick a server to see the map, the players and its rules.", "Escolha um servidor para ver o mapa, os jogadores e as regras."))
	primary(m, "join_button", tr("SB_JOIN", "Join", "Entrar"), [SND, "uiScript checkpassword"], DX, 902, DW)
	hints(m, tr("HINTS_SERVERS", "UP DOWN:choose|Enter:join|Esc:back", "UP DOWN:escolher|Enter:entrar|Esc:voltar"))
	return m


def demos_menu():
	m = Menu("demo", True, "Demos gravadas")
	m.onOpen = ["uiScript LoadDemos", "setfocus demolist"]	# sem o LoadDemos a lista fica vazia
	esc = [ESC, "close demo", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, "Demos", esc[1:])
	run = [SND, "close demo", "uiScript RunDemo"]
	section(m, L, 190, 1244, tr("DM_LIST", "Recorded games", "Partidas gravadas"))
	m.add(name="demolist", type=T_LISTBOX, style=LIST, r=(L, 216, 1244, 47 * 14), feeder=10, elementwidth=120, elementheight=47, elementtype=0,
		  rsSub=tr("DM_EMPTY", "No demos yet. Record one in a game with /record and stop with /stoprecord.", "Nenhuma demo ainda. Grave numa partida com /record e pare com /stoprecord."), doubleClick=run)
	panel(m, DX, 190, DW, 300, dark="0.72")
	text(m, DX + 28, 214, DW - 56, 34, tr("DM_HOW", "Recording", "Gravando"), size=30, font=F_DISPB, color=INK + "1")
	text(m, DX + 28, 262, DW - 56, 200, tr("DM_HOW_D", "Type /record name in the console during a game and /stoprecord to finish. Demos are saved in the demos folder of the mod and show up here.",
				 "Digite /record nome no console durante a partida e /stoprecord para terminar. As demos ficam na pasta demos do mod e aparecem aqui."), autowrapped=True)
	primary(m, "begin", tr("DM_PLAY", "Play demo", "Assistir"), run, DX, 902, DW)
	hints(m, tr("HINTS_DEMOS", "UP DOWN:choose|Enter:play|Esc:back", "UP DOWN:escolher|Enter:assistir|Esc:voltar"))
	return m


# ------------------------------------------------------------------ janelas dentro do jogo (ao lado do menu)
PX, PY, PW = 700, 190, 560


def team_menu():
	m = Menu("ingame_join", False, "Equipe (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	m.onESC = [ESC, "close ingame_join"]
	panel(m, PX, PY, PW, 482, tr("IG_JOIN", "Team", "Equipe"), dark="0.95", fit=True)
	teams = ["6", "7", "8", "9"]
	players = tr("TM_COUNT", "players", "jogadores")
	spec = (tr("TM_SPEC", "Spectate", "Assistir"), dict(rsSub=tr("TM_SPEC_D", "Watch without playing.", "Acompanhe sem jogar.")), "cmd team s")
	sets = [
		(dict(showCvar=teams), [
			(tr("TM_AUTO", "Auto", "Automática"), dict(rsSub=tr("TM_AUTO_D", "Joins the team with fewer players.", "Entra na equipe com menos jogadores.")), "cmd team free"),
			(tr("SC_BLUE", "Blue team", "Equipe azul"), dict(rsSub="*ui_tm2_cnt", rsUnit=players, rsColor=BLUE), "cmd team blue"),
			(tr("SC_RED", "Red team", "Equipe vermelha"), dict(rsSub="*ui_tm1_cnt", rsUnit=players, rsColor=RED), "cmd team red"), spec]),
		(dict(showCvar=["4"]), [
			(tr("TM_SINGLE", "Single duelist", "Duelista sozinho"), dict(rsSub=tr("TM_SINGLE_D", "Fight alone against the pair.", "Lute sozinho contra a dupla.")), "cmd duelteam single"),
			(tr("TM_DOUBLE", "Pair", "Dupla"), dict(rsSub=tr("TM_DOUBLE_D", "Fight in the pair against the single duelist.", "Lute na dupla contra o duelista sozinho.")), "cmd duelteam double"), spec]),
		(dict(hideCvar=["4"] + teams), [
			(tr("TM_JOIN", "Join the game", "Entrar no jogo"), dict(rsSub=tr("TM_JOIN_D", "Enter the arena as a fighter.", "Entre na arena para lutar.")), "cmd team free"), spec])]
	n = 0
	for vis, opts in sets:
		for i, (label, extra, cmd) in enumerate(opts):
			m.add(name="team_%d" % n, type=T_BUTTON, style=CHOICE, r=(PX + 28, PY + 82 + i * 94, PW - 56, 84), text=label, cvarTest="ui_about_gametype",
				  action=[SND, 'exec "%s"' % cmd, "uiScript closeingame"], **vis, **extra)
			n += 1
	return m


def vote_menu():
	m = Menu("ingame_vote", False, "Votação aberta, e o pedido de uma nova (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	m.onESC = [ESC, "close ingame_vote"]
	panel(m, PX, PY, PW, 352, dark="0.95")
	m.add(name="vote", style=VOTE, r=(PX + 28, PY + 28, PW - 56, 140), decoration=True)
	hw = (PW - 56 + 6) / 2
	primary(m, "yes", tr("YES", "Yes", "Sim"), [SND, 'exec "vote yes"', "uiScript closeingame"], PX + 28, PY + 186, hw, cvarTest="ui_rsVote", enableCvar=["1"])
	ghost(m, "no", tr("NO", "No", "Não"), [SND, 'exec "vote no"', "uiScript closeingame"], PX + 28 + hw - 6, PY + 186, hw, h=58, cvarTest="ui_rsVote", enableCvar=["1"])
	ghost(m, "call", tr("IG_CALLVOTE", "Call a vote", "Pedir votação"), [SND, "close ingame_vote", "open ingame_callvote"], PX + 28, PY + 268, PW - 56, h=54)
	return m


def callvote_menu():
	m = Menu("ingame_callvote", False, "Pedir votação (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	groups = ["cv_misc", "cv_type", "cv_map", "cv_kick"]
	hide_all = ["hide %s" % g for g in groups]
	m.onOpen = ["uiScript loadArenas", "uiScript resetmaplist"] + hide_all + ["show cv_misc"]
	m.onESC = [ESC, "close ingame_callvote"]
	x, y, w, h = PX, PY, 1124, 640
	panel(m, x, y, w, h, tr("IG_CALLVOTE", "Call a vote", "Pedir votação"), dark="0.95")
	ix, iw = x + 28, w - 56
	segments(m, ix, y + 82, 640, [(g, label, dict(rsGroupSel=g, action=[SND] + hide_all + ["show " + g])) for g, label in (
		("cv_misc", tr("CV_GENERAL", "General", "Geral")), ("cv_type", tr("SB_C_MODE", "Mode", "Modo")), ("cv_map", tr("SB_C_MAP", "Map", "Mapa")), ("cv_kick", tr("CV_KICK", "Kick", "Expulsar")))], prefix="tab")
	cy = y + 150
	for i, (label, cmd) in enumerate(((tr("CV_RESTART", "Restart the map", "Reiniciar o mapa"), "callvote map_restart"), (tr("CV_NEXT", "Next map", "Próximo mapa"), "callvote nextmap"),
									  (tr("CV_WARMUP", "Warm-up round", "Rodada de aquecimento"), "callvote g_doWarmup 1"))):
		m.add(name="cv_misc_%d" % i, group="cv_misc", type=T_BUTTON, style=CHOICE, r=(ix, cy + i * 74, 640, 64), text=label, action=[SND, 'exec "cmd %s"' % cmd, "uiScript closeingame"])
	m.add(name="cv_type_row", group="cv_type", type=T_OWNERDRAW, ownerdraw=245, style=ROW, r=(ix, cy, 640, RH), text=tr("CV_NEWMODE", "New mode", "Modo novo"), action=[SND])
	m.add(name="cv_maplist", group="cv_map", type=T_LISTBOX, style=LIST, r=(ix, cy, 520, 47 * 9), feeder=4, elementwidth=120, elementheight=47, elementtype=0, columns="1 0 480 64", action=[SND])
	m.add(name="cv_mapcard", group="cv_map", style=MAPCARD, r=(ix + 548, cy, iw - 548, 290), decoration=True)
	m.add(name="cv_kicklist", group="cv_kick", type=T_LISTBOX, style=LIST, r=(ix, cy, 640, 47 * 9), feeder=7, elementwidth=120, elementheight=47, elementtype=0, action=[SND])
	for g, script, color in (("cv_type", "voteGame", None), ("cv_map", "voteMap", None), ("cv_kick", "voteKick", RED)):
		primary(m, g + "_go", tr("IG_CALLVOTE", "Call a vote", "Pedir votação"), [SND, "uiScript " + script, "uiScript closeingame"], x + w - 28 - 300, y + h - 86, 300, group=g, rsColor=color)
	return m


def addbot_menu():
	m = Menu("ingame_addbot", False, "Adicionar bot (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	m.onESC = [ESC, "close ingame_addbot"]
	panel(m, PX, PY, PW, 336, tr("IG_BOTS", "Add bot", "Adicionar bot"), dark="0.95")
	end = rows(m, PX + 28, PY + 82, PW - 56, [
		dict(name="botname", type=T_OWNERDRAW, ownerdraw=239, text="Bot"),
		dict(name="botteam", type=T_OWNERDRAW, ownerdraw=241, text=tr("IG_JOIN", "Team", "Equipe"), cvarTest="g_gametype", disableCvar=["0", "1", "2", "3", "4", "5"]),
		dict(name="botskill", type=T_OWNERDRAW, ownerdraw=240, text=tr("AB_SKILL", "Level", "Nível"))])
	primary(m, "ok", tr("FV_ADD", "Add", "Adicionar"), [SND, "uiScript addBot", "uiScript closeingame"], PX + 28, end + 24, PW - 56)
	return m


# ------------------------------------------------------------------ criar partida
GT = "ui_netGameType"
TIMES = [(tr("NO_LIMIT", "No limit", "Sem limite"), 0)] + [("%d min" % n, n) for n in (5, 10, 15, 20, 30, 45, 60)]
KILLS = [("@RS_NO_LIMIT", 0)] + [(str(n), n) for n in (5, 10, 15, 20, 25, 30, 50, 100)]
WINS = [("@RS_NO_LIMIT", 0)] + [(str(n), n) for n in (1, 3, 5, 10, 15, 20, 30)]
PRESETS = [("@RS_PRESET_TRAIN", 1), ("@RS_PRESET_STD", 2), ("@RS_PRESET_HARD", 3)]
SLOTS = [210, 215, 211, 216, 212, 217, 213, 218, 214, 219, 280, 283, 281, 284, 282, 285]


def limit_rows():
	return [
		dict(name="normal", type=T_MULTI, cvar="timelimit", cvarFloatList=TIMES, text=tr("CG_TIME", "Time", "Tempo"), cvarTest=GT, hideCvar=["1", "2", "4"]),
		dict(name="normal", type=T_MULTI, cvar="duel_fraglimit", cvarFloatList=WINS, text=tr("CG_DUELS", "Wins", "Vitórias"), cvarTest=GT, showCvar=["1", "2"]),
		dict(name="normal", type=T_MULTI, cvar="fraglimit", cvarFloatList=KILLS, text=tr("CG_KILLS", "Points", "Pontos"), cvarTest=GT, showCvar=["0", "3"]),
		dict(name="normal", type=T_MULTI, cvar="capturelimit", cvarFloatList=WINS, text=tr("CG_CAPS", "Captures", "Capturas"), cvarTest=GT, showCvar=["5"]),
	]


def saber_rows():
	return [
		dict(name="options", type=T_YESNO, cvar="g_weaponDisable", text=tr("AD_SABERONLY", "Sabers only", "Só sabres"), cvarTest=GT, hideCvar=["1", "2", "4"]),
		dict(name="options", type=T_YESNO, cvar="g_duelWeaponDisable", text=tr("AD_SABERONLY", "Sabers only", "Só sabres"), cvarTest=GT, showCvar=["1", "2"])]


PRESET_ROW = dict(name="expert", type=T_MULTI, cvar="ui_rsPreset", cvarFloatList=PRESETS, rsColor=AMBER, text=tr("ST_PRESET", "Preset", "Preset"),
				  action=[SND, "uiScript rs_applyPreset"], descText=tr("CG_PRESET_D", "Resolve rules of this match. More in F7.", "Regras do Resolve nesta partida. Mais em F7."))


def map_column(m, act=None):
	x, w = 660, 640
	section(m, x, 190, w, tr("SB_C_MAP", "Map", "Mapa"))
	m.add(name="mapcard", style=MAPCARD, r=(x, 220, w, 290), decoration=True)
	m.add(name="maplist", type=T_LISTBOX, style=LIST, r=(x, 524, w, RH * 7), feeder=4, elementwidth=120, elementheight=RH, elementtype=0, columns="1 0 590 64", action=act or [SND])


def slot_column(m, live):
	x, w = 1364, 460
	section(m, x, 190, w, tr("CG_SLOTS", "Slots", "Vagas"))
	for i, od in enumerate(SLOTS):
		for nm, extra in ((("humanbotfield", dict(action=[SND])), ("humanbotnonfield", dict(decoration=True))) if live else (("botlist_slot", dict(action=[SND])),)):
			m.add(name=nm, type=T_OWNERDRAW, ownerdraw=od, style=ROW, r=(x, 216 + i * 41, w, 41), text=str(i + 1), **extra)


def create_menu():
	m = Menu("createserver", True, "Criar partida")
	m.onOpen = ["setcvartocvar password g_password", "uiScript loadArenas", "uiScript setBotButtons", "uiscript clampmaxplayers", "uiscript checkservername"]
	esc = [ESC, "close createserver", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, tr("NAV_CREATE", "Create game", "Criar partida"), esc[1:])
	end = rows(m, L, 190, 500, [
		("sec", tr("CG_GAME", "Match", "Partida")),
		dict(name="gametypefield", type=T_OWNERDRAW, ownerdraw=245, text=tr("SB_C_MODE", "Mode", "Modo"), action=[SND, "uiScript setBotButtons"]),
		dict(name="expert", type=T_EDIT, cvar="sv_hostname", maxChars=32, text=tr("CG_NAME", "Name", "Nome"), action=[SND, "uiscript checkservername"]),
		*limit_rows(),
		dict(name="expert", type=T_SLIDER, cvarFloat=("sv_maxclients", 8, 2, 32), text=tr("SB_C_PLAYERS", "Players", "Jogadores")),
		("sec", "Bots"),
		dict(name="expert", type=T_SLIDER, cvarFloat=("bot_minplayers", 0, 0, 32), text=tr("CG_MINPLAYERS", "Fill up to", "Completar até"), cvarTest=GT, hideCvar=["4"]),
		dict(name="expert", type=T_YESNO, cvar="g_siegeTeamSwitch", text=tr("CG_TEAMSWITCH", "Team switching", "Trocar de equipe"), cvarTest=GT, showCvar=["4"]),
		dict(name="difficultyfield", type=T_OWNERDRAW, ownerdraw=207, text=tr("AB_SKILL", "Level", "Nível"), cvarTest=GT, hideCvar=["4"]),
		("sec", tr("RC_RULES", "Rules", "Regras")), PRESET_ROW, *saber_rows(),
		dict(name="expert", type=T_YESNO, cvar="g_teamforcebalance", text=tr("CG_EVEN", "Even teams", "Equipes equilibradas"), cvarTest=GT, showCvar=["3", "4", "5"])], gap=24)
	ghost(m, "advanced", tr("CG_ADVANCED", "Advanced", "Avançado"), [SND, "close createserver", "open advancedcreateserver"], L, end + 22, rsFlow="%d 0" % m.flow)
	map_column(m)
	slot_column(m, True)
	primary(m, "accept", tr("CG_START", "Start", "Começar"), [SND, "uiScript setSiegeNoBots", "uiScript weaponDisable", "uiScript StartServer", "setcvartocvar password g_password", "close createserver"], DX, 896, DW)
	hints(m, tr("HINTS_CREATE", "LEFT RIGHT:change|Esc:back", "LEFT RIGHT:mudar|Esc:voltar"))
	return m


def advanced_menu():
	m = Menu("advancedcreateserver", True, "Criar partida: avançado")
	m.onOpen = ["uiScript setui_dualforcepower"]
	esc = [ESC, "close advancedcreateserver", "open createserver"]
	m.onESC = esc
	background(m, False)
	title(m, tr("CG_ADVANCED", "Advanced", "Avançado"), esc[1:], sub=tr("NAV_CREATE", "Create game", "Criar partida"))
	gt = GT
	yes_no_lim = [(tr("YES", "Yes", "Sim"), 0), (tr("NO", "No", "Não"), 1), (tr("AD_LIMITED", "Limited", "Limitado"), 2)]
	rows(m, L, 190, 820, [
		dict(kind="sec", text=tr("AD_COMBAT", "Combat", "Combate")),
		dict(name="normal", type=T_YESNO, cvar="g_friendlyfire", text=tr("AD_FF", "Friendly fire", "Fogo amigo"), cvarTest=gt, showCvar=["2", "3", "4", "5"]),
		dict(name="options", type=T_YESNO, cvar="g_weaponDisable", text=tr("AD_SABERONLY", "Sabers only", "Só sabres"), cvarTest=gt, hideCvar=["1", "2", "4"]),
		dict(name="options", type=T_YESNO, cvar="g_duelWeaponDisable", text=tr("AD_SABERONLY", "Sabers only", "Só sabres"), cvarTest=gt, showCvar=["1", "2"]),
		dict(name="options", type=T_YESNO, cvar="g_privateDuel", text=tr("AD_CHALLENGE", "Allow saber challenge", "Permitir desafio de sabre"), cvarTest=gt, showCvar=["0", "3"]),
		dict(name="normal", type=T_OWNERDRAW, ownerdraw=286, text=tr("AD_MASTERY", "Force mastery", "Domínio da Força"), cvarTest=gt, hideCvar=["4"]),
		dict(name="options", type=T_YESNO, cvar="g_forcePowerDisable", text=tr("AD_NOFORCE", "No Force", "Sem a Força"), cvarTest=gt, hideCvar=["1", "2", "4"],
			 action=["uiScript forcePowersDisable", 'play "sound/interface/button1.wav"']),
		dict(name="options", type=T_MULTI, cvar="g_forcePowerDisable", text=tr("AD_POWERS", "Force powers", "Poderes da Força"), cvarFloatList=yes_no_lim,
			 cvarTest=gt, showCvar=["1", "2"], action=["uiScript dualForcePowers", 'play "sound/interface/button1.wav"']),
		dict(name="expert", type=T_YESNO, cvar="g_saberLocking", text=tr("AD_LOCKS", "Saber locks", "Travamento de sabres")),
		dict(kind="sec", text=tr("AD_RULES", "Game rules", "Regras do jogo")),
		dict(name="expert", type=T_YESNO, cvar="g_teamautojoin", text=tr("AD_AUTOJOIN", "Auto join a team", "Entrar numa equipe sozinho")),
		dict(name="options", type=T_YESNO, cvar="g_forceBasedTeams", text=tr("AD_SIDETEAMS", "Light and dark teams", "Equipes da Luz e do Lado Sombrio"), cvarTest=gt, showCvar=["3", "5"]),
	])
	rows(m, 1004, 190, 820, [
		dict(kind="sec", text=tr("AD_SERVER", "Server", "Servidor")),
		dict(name="auto_map_cycle", type=T_YESNO, cvar="g_autoMapCycle", text=tr("AD_CYCLE", "Change map automatically", "Trocar de mapa sozinho")),
		dict(name="expert", type=T_YESNO, cvar="g_allowvote", text=tr("AD_VOTING", "Allow votes", "Permitir votações")),
		dict(name="normal", type=T_MULTI, cvar="ui_dedicated", text=tr("AD_DEDICATED", "Dedicated server", "Servidor dedicado"),
			 cvarFloatList=[(tr("NO", "No", "Não"), 0), (tr("AD_LAN", "Local network", "Rede local"), 1), (tr("AD_INTERNET", "Internet", "Internet"), 2)]),
		dict(name="expert", type=T_EDIT, cvar="g_password", maxChars=24, text=tr("SB_PASSWORD", "Password", "Senha")),
		dict(kind="sec", text=tr("AD_CONNECTION", "Connection", "Conexão")),
		dict(name="normal", type=T_YESNO, cvar="sv_pure", text=tr("AD_PURE", "Pure server", "Servidor puro")),
		dict(name="expert", type=T_YESNO, cvar="sv_allowdownload", text=tr("AD_DOWNLOAD", "Allow downloads", "Permitir downloads")),
		dict(name="expert", type=9, cvar="sv_minping", maxChars=4, text=tr("AD_MINPING", "Minimum ping", "Ping mínimo")),
		dict(name="expert", type=9, cvar="sv_maxping", maxChars=4, text=tr("AD_MAXPING", "Maximum ping", "Ping máximo")),
		dict(name="expert", type=9, cvar="sv_maxrate", maxChars=6, text=tr("AD_MAXRATE", "Maximum rate", "Taxa máxima")),
		dict(name="expert", type=9, cvar="sv_reconnectlimit", maxChars=3, text=tr("AD_RECONNECT", "Reconnect limit (s)", "Espera para reconectar (s)")),
	])
	primary(m, "done", tr("DONE", "Done", "Pronto"), [SND] + esc[1:])
	hints(m, tr("HINTS_CREATE", "LEFT RIGHT:change|Esc:back", "LEFT RIGHT:mudar|Esc:voltar"))
	return m


def quick_menu():
	m = Menu("quickgame", True, "Jogo rápido: modo, mapa e bots numa tela só")
	m.onOpen = ["uiScript loadArenas", "uiScript checkforsiege"]
	esc = [ESC, "close quickgame", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, tr("NAV_QUICK", "Quick game", "Jogo rápido"), esc[1:])
	rows(m, L, 190, 500, [
		("sec", tr("CG_GAME", "Match", "Partida")),
		dict(name="solo_gametypefield", type=T_OWNERDRAW, ownerdraw=245, text=tr("SB_C_MODE", "Mode", "Modo"), action=[SND, "uiScript checkforsiege"]),
		*limit_rows(),
		dict(name="expert_button", type=T_SLIDER, cvarFloat=("sv_maxclients", 8, 2, 32), text=tr("SB_C_PLAYERS", "Players", "Jogadores")),
		("sec", "Bots"),
		dict(name="expert_button", type=T_SLIDER, cvarFloat=("bot_minplayers", 0, 0, 32), text=tr("CG_MINPLAYERS", "Fill up to", "Completar até")),
		dict(name="difficulty_button", type=T_OWNERDRAW, ownerdraw=207, text=tr("AB_SKILL", "Level", "Nível")),
		("sec", tr("RC_RULES", "Rules", "Regras")), PRESET_ROW, *saber_rows(),
		dict(name="options", type=T_YESNO, cvar="g_forcePowerDisable", text=tr("AD_NOFORCE", "No Force", "Sem a Força"), cvarTest=GT, hideCvar=["4"], action=["uiScript forcePowersDisable", SND]),
		dict(name="normal", type=T_OWNERDRAW, ownerdraw=286, text=tr("AD_MASTERY", "Force mastery", "Domínio da Força"), cvarTest=GT, hideCvar=["4"])], gap=24)
	map_column(m)
	slot_column(m, False)
	primary(m, "accept", tr("PLAY_NOW", "Play", "Jogar"), [SND, "uiScript weaponDisable", 'setcvar ui_singlePlayerActive "1"', "uiScript StartServer", "close quickgame"], DX, 896, DW)
	hints(m, tr("HINTS_CREATE", "LEFT RIGHT:change|Esc:back", "LEFT RIGHT:mudar|Esc:voltar"))
	return m


# ------------------------------------------------------------------ personagem
# nomes das telas: menu principal ou dentro do jogo (lá os nomes são os do jogo, para o motor achar)
CHAR_MAIN = dict(model="playerMenu", custom="playerMenu2", saber="saberMenu", profile="playerProfile", force=None, home="main", ingame=False)
CHAR_GAME = dict(model="ingame_player", custom="ingame_player2", saber="ingame_saber", profile="ingame_profile", force="ingame_playerforce", home="ingame", ingame=True)
HINTS_CHAR = tr("HINTS_CHAR", "Q E:change tab|Enter:choose|Esc:back", "Q E:trocar de aba|Enter:escolher|Esc:voltar")


def char_head(m, current, N, esc):
	title(m, tr("NAV_PROFILE", "Character", "Personagem"), esc)
	tabs = [(N["model"], tr("CH_TAB_MODEL", "Model", "Modelo")), (N["custom"], tr("CH_TAB_CUSTOM", "Custom", "Personalizar")), (N["saber"], tr("CH_TAB_SABER", "Saber", "Sabre"))]
	if N["force"]:
		tabs.append((N["force"], tr("CH_FORCE", "Force", "Força")))
	tabs.append((N["profile"], tr("CH_TAB_PROFILE", "Profile", "Perfil")))
	x = L
	for name, label in tabs:
		act = [SND]
		if current == N["saber"]:
			act.append('uiScript "updatesabercvars"')
		if current == N["custom"] and name != N["model"]:
			act.append('uiScript "updatecharmodel"')
		if name == N["force"]:
			act.append("uiScript updateForceStatus")
		w = round(label_w(label, "inter-latin-600-normal.ttf", 19) + 62)
		kw = dict(name="tab_" + name, type=T_BUTTON, style=TAB, r=(x, 152, w, 46), text=label, action=act + ["close " + current, "open " + name])
		if name == current:
			kw["rsSel"] = ("", "")
			kw["action"] = [SND]
		m.add(**kw)
		x += w - 2


def body(m, r, script_kyle=True, anim="BOTH_STAND1", angle=200, model=None):
	m.add(name="character", type=7, r=r, decoration=True,
		  raw=['model_g2anim\t\t"%s"' % anim, 'asset_model\t\t"%s"' % (model or "models/players/kyle/model.glm"), "model_angle\t\t%d" % angle,
			   "model_g2mins\t\t-10 -15 -10", "model_g2maxs\t\t20 15 30", "model_rotation\t\t50", "model_fovx\t\t50", "model_fovy\t\t50", "isCharacter\t\t1"])


def player_menu(N=CHAR_MAIN):
	ing = N["ingame"]
	m = Menu(N["model"], not ing, "Personagem: nome, cor da equipe e modelo" + (" (no jogo)" if ing else ""))
	m.onOpen = ['uiScript update "ui_GetName"'] + (["uiScript updateForceStatus"] if ing else []) + ["uiScript rs_profileModel"]
	m.onClose = ['uiScript update "ui_SetName"'] + (["uiScript updateForceStatus"] if ing else [])
	esc = [ESC, "close " + N["model"], "open " + N["home"]]
	m.onESC = esc
	background(m, ing, "model")
	body(m, (1040, 150, 820, 820))
	char_head(m, N["model"], N, esc[1:])
	rows(m, L, 236, 760, [
		("sec", tr("CH_YOU", "You", "Você")),
		dict(name="namefield", type=T_EDIT, cvar="ui_Name", maxChars=32, text=tr("CG_NAME", "Name", "Nome")),
		dict(name="setcolor", type=T_OWNERDRAW, ownerdraw=287, text=tr("CH_TEAMCOLOR", "Team colors", "Cores da equipe"))])
	section(m, L, 384, 760, tr("CH_MODELS", "Models", "Modelos"))
	m.add(name="headlist", type=T_LISTBOX, style=IMAGELIST, r=(L - 4, 414, 768, 540), feeder=12, elementwidth=124, elementheight=135, elementtype=1, action=[SND, "uiScript rs_profileModel"])
	if ing:
		# mesmos nomes e grupos do original: o jogo mostra um ou outro (UI_UpdateForceStatus)
		primary(m, "applycurrent", tr("APPLY", "Apply", "Aplicar"), [SND, 'uiScript setForce "none"', "uiScript closeingame"], group="playerapply")
		primary(m, "applyjoin", tr("CH_JOIN", "Join game", "Entrar no jogo"), [SND, 'uiScript setForce "free"', "uiScript closeingame"], group="playerforcejoin")
	else:
		primary(m, "next", tr("DONE", "Done", "Pronto"), [SND] + esc[1:])
	hints(m, HINTS_CHAR)
	return m


def char_done(m, N, update):
	if N["ingame"]:	# volta para Modelo, onde fica o Aplicar
		primary(m, "done", tr("DONE", "Done", "Pronto"), [SND, update, "close " + m.name, "open " + N["model"]])
	else:
		primary(m, "apply", tr("APPLY", "Apply", "Aplicar"), [SND, update, "close " + m.name, "open main"])


def player2_menu(N=CHAR_MAIN):
	ing = N["ingame"]
	m = Menu(N["custom"], not ing, "Personagem próprio: espécie, cor e partes" + (" (no jogo)" if ing else ""))
	m.onOpen = ['uiScript "getcharcvars"', 'uiScript "character"', "show heads", "hide torso", "hide lower"]
	if ing:
		m.onClose = ["uiScript updateForceStatus"]
	esc = [ESC, "close " + N["custom"], "open " + N["model"]]
	m.onESC = esc
	background(m, ing, "model")
	body(m, (315, 189, 2250, 2250), anim="BOTH_WALK1", angle=180, model="ui_char_model")
	char_head(m, N["custom"], N, esc[1:])
	w = 760
	rows(m, L, 236, w, [("sec", tr("CH_BASE", "Base", "Base")),
		dict(name="speciesbut", type=T_MULTI, text=tr("CH_SPECIES", "Species", "Espécie"), cvar="ui_char_model", feeder=19, raw=["cvarStrList\t\tfeeder"],
			 action=[SND, 'uiScript "characterchanged"', 'uiScript "resetcharacterlistboxes"'])])
	section(m, L, 336, w, tr("CH_COLOR", "Color", "Cor"))
	m.add(name="colorbox", group="tints", type=T_LISTBOX, style=IMAGELIST, r=(L - 4, 366, w + 8, 110), feeder=23, elementwidth=85, elementheight=85, elementtype=1, raw=["horizontalscroll"],
		  action=['play "sound/interface/choose_color.wav"'])
	section(m, L, 502, w, tr("CH_PARTS", "Appearance", "Aparência"))
	parts = [("headbut", "heads", tr("CH_HEAD", "Head", "Cabeça")), ("torsobut", "torso", tr("CH_TORSO", "Torso", "Tronco")), ("legsbut", "lower", tr("CH_LEGS", "Legs", "Pernas"))]
	segments(m, L, 540, w, [(nm, label, dict(rsGroupSel=grp, action=[SND, "show " + grp] + ["hide " + g for _, g, _ in parts if g != grp])) for nm, grp, label in parts], prefix="part")
	for nm, grp, fd, snd in (("headlistbox", "heads", 20, "choose_head"), ("torsolistbox", "torso", 21, "choose_torso"), ("lowerlistbox", "lower", 22, "choose_head")):
		m.add(name=nm, group=grp, type=T_LISTBOX, style=IMAGELIST, r=(L - 4, 600, w + 8, 220), feeder=fd, elementwidth=192, elementheight=192, elementtype=1, forecolor="-1", raw=["horizontalscroll"],
			  action=['play "sound/interface/%s.wav"' % snd, 'uiScript "char_skin"'])
	char_done(m, N, 'uiScript "updatecharmodel"')
	hints(m, HINTS_CHAR)
	return m


def trail_styles():
	return [("Resolve", 2), (tr("TRAIL_SHARP", "Precise", "Preciso"), 3), (tr("TRAIL_JKA", "Classic (JKA)", "Clássico (JKA)"), 1), (tr("TRAIL_OFF", "No trail", "Sem rastro"), 0)]


def saber_menu(N=CHAR_MAIN):
	ing = N["ingame"]
	m = Menu(N["saber"], not ing, "Sabre: tipo, cabo, cristal, estilo e rastro" + (" (no jogo)" if ing else ""))
	m.onOpen = ["uiScript setsaberboxesandhilts", 'uiScript "getsabercvars"', 'uiScript "saber_hilt"', 'uiScript "saber_color"', 'uiScript "saber2_hilt"', 'uiScript "saber2_color"', "uiScript getsaberhiltinfo"]
	esc = [ESC, 'uiScript "updatesabercvars"', "close " + N["saber"], "open " + N["model"]]
	m.onESC = esc
	background(m, ing, "model")
	# lâminas em 3D à direita, acima das barras da cor livre (o jogo monta o cabo e a cor pelas cvars ui_saber*)
	common = ["model_angle\t\t180", "model_rotation\t\t20", "model_g2mins\t\t0 0 0", "model_g2maxs\t\t20 20 20", "model_fovx\t\t75", "model_fovy\t\t75"]
	m.add(name="saber", type=7, r=(760, -490, 1395, 1395), decoration=True, raw=['asset_model\t\t"models/weapons2/saber_reborn/saber_w.glm"', "isSaber\t\t\t1"] + common)
	m.add(name="saber2", type=7, r=(760, -380, 1395, 1395), decoration=True, cvarTest="ui_saber_type", hideCvar=["single", "staff"],
		  raw=['asset_model\t\t"models/weapons2/saber_reborn/saber_w.glm"', "isSaber2\t\t1"] + common)
	char_head(m, N["saber"], N, esc[1:])
	x, w = L, 760
	st = "ui_saber_type"
	section(m, x, 236, w, tr("SB2_TYPE", "Type", "Tipo"))
	refresh = ['uiScript "saber_type"', 'uiScript "saber_hilt"', 'uiScript "saber_color"', 'uiScript "saber2_hilt"', 'uiScript "saber2_color"', 'uiScript "rsSyncHilts"']
	segments(m, x, 270, w, [(val, label, dict(rsSel=(st, val), action=['play "sound/interface/choose_saber.wav"', 'setcvar ui_saber_type "%s"' % val] + refresh[:1] + extra + refresh[1:])) for val, label, extra in (
		("single", tr("SB2_SINGLE", "One saber", "Um sabre"), ['setcvar ui_saber "single_1"', 'setcvar ui_saber2 "none"']),
		("dual", tr("SB2_DUAL", "Two sabers", "Dois sabres"), ['setcvar ui_saber "single_1"', 'setcvar ui_saber2 "single_1"']),
		("staff", tr("SB2_STAFF", "Staff", "Bastão"), ['setcvar ui_saber "dual_1"', 'setcvar ui_saber2 "none"']))], prefix="typebut")
	section(m, x, 338, w, tr("SB2_HILT", "Hilt", "Cabo"))
	hl = dict(type=T_LISTBOX, style=LIST, elementwidth=120, elementheight=42, elementtype=0, cvarTest=st, rsUnit=tr("INUSE", "in use", "em uso"))
	hs = 'play "sound/interface/choose_hilt.wav"'
	half = w / 2 - 8
	for nm, hx, hw, fd, hide, scr, upd in (("hiltbut", x, w, 0x2b, ["staff", "dual"], "setscreensaberhilt", "saber_hilt"), ("hiltbut_staves", x, w, 0x2c, ["single", "dual"], "setscreensaberstaff", "saber_hilt"),
										   ("hiltbut1", x, half, 0x2b, ["single", "staff"], "setscreensaberhilt1", "saber_hilt"), ("hiltbut2", x + w / 2 + 8, half, 0x2b, ["single", "staff"], "setscreensaberhilt2", "saber2_hilt")):
		m.add(name=nm, r=(hx, 364, hw, 42 * 5), feeder=fd, hideCvar=hide, action=[hs, 'uiScript "%s"' % scr, 'uiScript "%s"' % upd], **hl)
	section(m, x, 600, w, tr("SB2_KYBER", "Kyber crystal", "Cristal kyber"))
	colors = [("blue", "0.25 0.55 1 1"), ("green", "0.25 1 0.35 1"), ("orange", "1 0.55 0.1 1"), ("purple", "0.75 0.3 1 1"), ("yellow", "1 0.92 0.2 1"), ("red", "1 0.15 0.18 1"), ("rgb", "1 1 1 1")]
	cw = (w - 6 * 8) / 7
	for row, (cv, suffix) in enumerate((("ui_saber_color", ""), ("ui_saber2_color", "2"))):
		extra = dict(cvarTest=st, hideCvar=["single", "staff"]) if row else {}	# a coluna se fecha sem a segunda fila
		for i, (cn, rgb) in enumerate(colors):
			m.add(name="%sicon%s" % (cn, suffix), type=T_BUTTON, style=SWATCH, r=(round(x + i * (cw + 8), 1), 632 + row * 84, round(cw, 1), 76), rsColor=rgb, rsSel=(cv, cn), rsFlow="1 84" if row and not i else "1 0" if row else None,
				  action=['play "sound/interface/choose_blade.wav"', 'setcvar %s "%s"' % (cv, cn)], **extra)
	# estilos de luta: só com um sabre
	m.flow = 1
	show = dict(cvarTest="ui_rsStyleShow", rsFlow="1 0")
	cs = 'play "sound/interface/choose_saber.wav"'
	section(m, x, 814, w, tr("SB2_STYLES", "Fighting style", "Estilo de luta"), hideCvar=["0"], cvarTest="ui_rsStyleShow", rsFlow="1 144")
	segments(m, x, 846, w, [(val, lab, dict(rsSel=("rs_styleMain", val), hideCvar=["0"], action=[cs, 'setcvar rs_styleMain "%s"' % val], **show)) for val, lab in (
		("0", tr("ST_CLASSIC", "Classic", "Clássico")), ("4", "Desann + 1"), ("5", "Tavion + 1"), ("6", "Saber & Blaster Pistol"))], weights=[1, 1, 1, 1.7], prefix="style")
	text(m, x + 2, 896, w, 34, tr("ST_CLASSIC_D", "The style key goes through Fast, Medium and Strong.", "A tecla de estilo passa por Rápido, Médio e Forte."), size=18, color=INK + "0.75", showCvar=["1"], **show)
	segments(m, x, 895, w, [(val, lab, dict(rsSel=("rs_stylePair", val), showCvar=["2"], action=[cs, 'setcvar rs_stylePair "%s"' % val], **show)) for val, lab in (
		("1", tr("ST_FAST", "Fast", "Rápido")), ("2", tr("ST_MEDIUM", "Medium", "Médio")), ("3", tr("ST_STRONG", "Strong", "Forte")))], h=40, prefix="stylepair")
	segments(m, x, 895, w, [(val, lab, dict(rsSel=("rs_pistolStyle", val), showCvar=["3"], action=[cs, 'setcvar rs_pistolStyle "%s"' % val], **show)) for val, lab in (
		("4", tr("ST_PDESANN", "Desann's swings", "Golpes de Desann")), ("5", tr("ST_PTAVION", "Tavion's swings", "Golpes de Tavion")))], h=40, prefix="stylepistol")
	tr("ST_MEDIUM", "Medium", "Médio")
	# rastro
	rows(m, x, 958, w, [("sec", tr("FX_TRAIL", "Trail", "Rastro")),
		dict(name="trail", type=T_MULTI, text=tr("SB2_TRAIL_STYLE", "Style", "Estilo"), cvar="rs_trail", cvarFloatList=trail_styles()),
		dict(name="trail_time", type=T_SLIDER, text=tr("SB2_TRAIL_TIME", "Length", "Duração"), cvarFloat=("rs_trailTime", 18, 8, 60), rsUnit="ms", cvarTest="rs_trail", showCvar=["2"]),
		dict(name="trail_time_sharp", type=T_SLIDER, text="@RS_SB2_TRAIL_TIME", cvarFloat=("rs_trailTimeSharp", 10, 3, 40), rsUnit="ms", cvarTest="rs_trail", showCvar=["3"])], rh=42, flow=1)
	# cor livre: barras embaixo da prévia, na coluna do sabre que está com o cristal colorido
	rx, rw, ry = 940, 580, 740
	section(m, rx, ry, rw, tr("SB2_RGB", "Your own color (RGB)", "Cor livre (RGB)"), cvarTest="ui_rsRgbShow", hideCvar=["0"])
	hw = (rw - 20) // 2
	for i, (ch, col, lab) in enumerate((("R", "0.95 0.25 0.25 1", tr("X_R", "Red", "Vermelho")), ("G", "0.3 0.9 0.35 1", tr("X_G", "Green", "Verde")), ("B", "0.35 0.55 1 1", tr("X_B", "Blue", "Azul")))):
		for suffix, n, sx, sw, when in (("", 1, rx, rw, ["s1"]), ("_l", 1, rx, hw, ["d1", "d12"]), ("_r", 2, rx + hw + 20, hw, ["d2", "d12"])):
			m.add(name="rgb_%s%s" % (ch.lower(), suffix), type=T_SLIDER, style=ROW, r=(sx, ry + 26 + i * RH, sw, RH), rsColor=col, text=lab if suffix == "" else "%s%d" % (ch, n),
				  cvarFloat=("ui_rs%s%d" % (ch, n), 0, 0, 255), cvarTest="ui_rsRgbShow", showCvar=when, action=[SND])
	char_done(m, N, 'uiScript "updatesabercvars"')
	hints(m, HINTS_CHAR)
	return m


def profile_menu(N=CHAR_MAIN):
	"""os números do jogador (cvar rs_profile, contados no cgame; ui_resolve.c prepara as cvars ui_rsPf*)"""
	ing = N["ingame"]
	m = Menu(N["profile"], not ing, "Perfil: os seus números" + (" (no jogo)" if ing else ""))
	esc = [ESC, "close " + N["profile"], "open " + N["home"]]
	m.onOpen = ["uiScript rs_profileModel", "hide pf_confirm", "show pf_reset"]
	m.onESC = esc
	background(m, ing, "modelleft")
	body(m, (20, 190, 800, 800))
	char_head(m, N["profile"], N, esc[1:])
	m.add(name="me", style=PLAYERCARD, r=(L, 958, 420, 74), decoration=True)
	x0, w = 944, 880
	segments(m, x0, 236, 430, [(str(i), l, dict(rsSel=("ui_rsPfWho", str(i)), action=[SND, "setcvar ui_rsPfWho %d" % i])) for i, l in enumerate((tr("PF_ALL", "All", "Tudo"), tr("PF_PEOPLE", "People", "Pessoas"), "Bots"))], prefix="who")
	big = [(tr("PF_KILLS_L", "kills", "kills"), "ui_rsPfKills"), (tr("PF_DUELSW", "duels won", "duelos vencidos"), "ui_rsPfDuels"),
		   (tr("PF_PB", "perfect blocks", "perfeitos"), "ui_rsPfPerfect"), (tr("PF_STREAK_S", "kills without dying", "kills sem morrer"), "ui_rsPfStreak")]
	cw = 211
	for i, (label, cv) in enumerate(big):
		x = x0 + i * 223
		m.add(name="pfp%d" % i, style=PANEL, r=(x, 306, cw, 130), decoration=True)
		text(m, x + 20, 326, cw - 30, 56, None, size=54, font=F_DISPB, color=INK + "1", name="pfv%d" % i, cvar=cv)
		text(m, x + 20, 390, cw - 30, 26, label, size=18, name="pfl%d" % i)
	hw = 424
	for key, x, sec, items in (
		("a", x0, tr("RG_COMBAT", "Combat", "Combate"), [
			(tr("PF_DEATHS", "Deaths", "Mortes"), "ui_rsPfDeaths"), (tr("PF_KD", "Kills per death", "Kills por morte"), "ui_rsPfKD"), (tr("PF_DEC", "Decisive blows", "Golpes decisivos"), "ui_rsPfDecisive"),
			(tr("PF_SHOT", "Returned shots", "Tiros devolvidos"), "ui_rsPfShots"), (tr("PF_PBR", "Perfect per block", "Perfeitos por bloqueio"), "ui_rsPfPerfectRate")]),
		("b", x0 + w - hw, tr("RC_DUEL", "Duels", "Duelos"), [
			(tr("PF_DW", "Won", "Vencidos"), "ui_rsPfWon"), (tr("PF_DT", "Total", "Total"), "ui_rsPfTotal"), (tr("PF_DPR", "Win rate", "Aproveitamento"), "ui_rsPfDuelsRate"),
			(tr("PF_DS", "Best streak", "Melhor sequência"), "ui_rsPfDuelStreak"), (tr("PF_DB", "Without losing health", "Sem perder vida"), "ui_rsPfClean")])):
		section(m, x, 474, hw, sec)
		for i, (lab, cv) in enumerate(items):
			m.add(name="pfkv_%s%d" % (key, i), style=KV, r=(x, 500 + i * 44, hw, 44), decoration=True, text=lab, cvar=cv)
	text(m, x0, 744, w, 28, tr("PF_NOTE", "Saved on this computer. Only you can see it. Bots includes NPCs.", "Guardado neste computador. Só você vê. Bots inclui os NPCs."), size=18, color=INK + "0.7", name="note")
	ghost(m, "reset", tr("PF_RESET", "Reset numbers", "Zerar números"), [SND, "hide pf_reset", "show pf_confirm"], x0, 790, group="pf_reset")
	text(m, x0, 790, 330, 48, tr("PF_RESET_Q", "Erase all of them for good?", "Apagar todos de vez?"), group="pf_confirm", visible=0, name="reset_q")
	b = ghost(m, "reset_yes", tr("PF_RESET_Y", "Erase", "Apagar"), [SND, "uiScript rs_profileReset", "hide pf_confirm", "show pf_reset"], x0 + 330, 790, group="pf_confirm", visible=0, rsColor=RED)
	ghost(m, "reset_no", tr("PF_RESET_N", "Keep", "Manter"), [SND, "hide pf_confirm", "show pf_reset"], b, 790, group="pf_confirm", visible=0)
	hints(m, HINTS_CHAR)
	return m


def force_menu():
	"""Força (dentro do jogo): posto, lado, montagens salvas e o nível de cada poder; nomes e grupos do original"""
	N = CHAR_GAME
	m = Menu(N["force"], False, "Força (dentro do jogo)")
	m.onOpen = ['uiScript setForce "none"']
	m.onClose = ['uiScript setForce "none"']
	esc = [ESC, "close " + N["force"], "open " + N["model"]]
	m.onESC = esc
	background(m, True)
	char_head(m, N["force"], N, esc[1:])
	x, w = L, 500
	rows(m, x, 236, w, [
		("sec", tr("FC_RANK_SEC", "Mastery", "Domínio")),
		dict(name="rankdisplay", type=T_OWNERDRAW, ownerdraw=258, text=tr("FC_RANK", "Rank", "Posto"), decoration=True),
		dict(name="setside", group="playersettingforcegroup", type=T_OWNERDRAW, ownerdraw=257, text=tr("FC_SIDE", "Side", "Lado"),
			 descText=tr("FC_SIDE_D", "Light or dark side: each one opens its own powers.", "Lado da Luz ou Sombrio: cada um abre os seus poderes."))])
	m.add(name="setpoints", type=T_OWNERDRAW, ownerdraw=288, style=TEXT, r=(x + 20, 372, 440, 76), font=F_DISPB, textscale=7.6, forecolor=AMBER, decoration=True, rsUnit=tr("FC_POINTS", "points left", "pontos livres"))
	section(m, x, 474, w, tr("FC_TEMPLATES", "Saved setups", "Montagens salvas"))
	m.add(name="fcflist", type=T_LISTBOX, style=LIST, r=(x, 500, w, RH * 5), feeder=0x10, elementwidth=155, elementheight=RH, elementtype=0, columns="1 0 460 250",
		  text=tr("FC_TEMPLATES", "Saved setups", "Montagens salvas"), descText=tr("FC_TEMPLATES_D", "Load a saved setup of powers.", "Carrega uma montagem de poderes salva."), action=[SND])
	rows(m, x, 752, w, [dict(name="namefield", type=T_EDIT, cvar="ui_SaveFCF", maxChars=24, text=tr("CG_NAME", "Name", "Nome"))])
	ghost(m, "templatesave", tr("FC_SAVE", "Save setup", "Salvar montagem"), [SND, "uiScript saveTemplate"], x, 816, group="playerforcetemplatesave")
	# poderes: clique sobe um nível, botão direito desce (UI_ForcePowerRank_HandleKey)
	x2, w2 = 680, 620

	def power(name, od, label, desc, yy, group, **kw):
		m.add(name=name, group=group, type=T_OWNERDRAW, ownerdraw=od, style=ROW, r=(x2, yy, w2, 43), text=label, descText=desc, action=[SND], **kw)
	core = [("setfp_jump", 260, tr("FP_JUMP", "Jump", "Pulo"), tr("FP_JUMP_D", "Higher jumps at each level.", "Pulos mais altos a cada nível.")),
			("setfp_push", 262, tr("FP_PUSH", "Push", "Empurrão"), tr("FP_PUSH_D", "Only knocks down those with 80 or more Posture. The others are pushed.", "Só derruba quem está com 80 ou mais de Postura. Nos outros, empurra.")),
			("setfp_pull", 263, tr("FP_PULL", "Pull", "Puxão"), tr("FP_PULL_D", "Only knocks down those with 80 or more Posture. The others are pulled.", "Só derruba quem está com 80 ou mais de Postura. Nos outros, puxa.")),
			("setfp_speed", 261, tr("FP_SPEED", "Speed", "Velocidade"), tr("FP_SPEED_D", "You move faster for a while.", "Você se move mais rápido por um tempo.")),
			("setfp_see", 273, tr("FP_SEE", "Sense", "Percepção"), tr("FP_SEE_D", "Shows players through walls and helps against mind tricks.", "Mostra jogadores através das paredes e ajuda contra truques mentais."))]
	light = [("setfp_absorb", 269, tr("FP_ABSORB", "Absorb", "Absorver"), tr("FP_ABSORB_D", "Force attacks used on you give you Force instead.", "Ataques da Força contra você viram Força para você.")),
			 ("setfp_healself", 259, tr("FP_HEAL", "Heal", "Cura"), tr("FP_HEAL_D", "Turns Force into health.", "Troca Força por vida.")),
			 ("setfp_protect", 268, tr("FP_PROTECT", "Protect", "Proteção"), tr("FP_PROTECT_D", "Physical damage is lower while it lasts.", "O dano físico diminui enquanto ela dura.")),
			 ("setfp_mindtrick", 264, tr("FP_TRICK", "Mind trick", "Truque mental"), tr("FP_TRICK_D", "The targets stop seeing you.", "Os alvos deixam de ver você."))]
	dark = [("setfp_grip", 265, tr("FP_GRIP", "Grip", "Estrangular"), tr("FP_GRIP_D", "Holds and chokes the target. It never turns sabers off in Resolve.", "Segura e sufoca o alvo. No Resolve, nunca desliga sabres.")),
			("setfp_drain", 272, tr("FP_DRAIN", "Drain", "Drenar"), tr("FP_DRAIN_D", "Takes Force from the target and turns it into health.", "Tira Força do alvo e transforma em vida.")),
			("setfp_lightning", 266, tr("FP_LIGHTNING", "Lightning", "Relâmpago"), tr("FP_LIGHTNING_D", "Damage while held. A raised guard can block it from the front.", "Dano enquanto segura. A guarda erguida pode defender de frente.")),
			("setfp_rage", 267, tr("FP_RAGE", "Rage", "Fúria"), tr("FP_RAGE_D", "Faster and tougher, at the cost of your health.", "Mais rápido e resistente, ao custo da sua vida."))]
	saber = [("setfp_saberattack", 274, tr("FP_SABERATK", "Saber offense", "Ataque de sabre"), tr("FP_SABERATK_D", "Opens the fighting styles.", "Abre os estilos de luta.")),
			 ("setfp_saberdefend", 275, tr("FP_SABERDEF", "Saber defense", "Defesa de sabre"), tr("FP_SABERDEF_D", "Returns shots and, in Resolve, blocks Lightning.", "Devolve tiros e, no Resolve, defende o Relâmpago.")),
			 ("setfp_saberthrow", 276, tr("FP_SABERTHROW", "Saber throw", "Arremesso de sabre"), tr("FP_SABERTHROW_D", "Throws the saber and brings it back.", "Arremessa o sabre e o traz de volta."))]
	y = 236
	section(m, x2, y, w2, tr("FC_CORE", "Core powers", "Poderes básicos"))
	y += 26
	for p in core:
		power(*p, y, "playersettingforcegroup")
		y += 43
	# Luz e Lado Sombrio dividem o lugar: o jogo mostra um grupo ou o outro conforme o lado
	y += 20
	section(m, x2, y, w2, tr("FC_LIGHT", "Light side", "Lado da Luz"), group="lightpowers", name="sec_light")
	section(m, x2, y, w2, tr("FC_DARK", "Dark side", "Lado Sombrio"), group="darkpowers", name="sec_dark", rsColor=RED)
	y += 26
	for a, b in zip(light, dark):
		power(*a, y, "lightpowers")
		power(*b, y, "darkpowers")
		y += 43
	hide = dict(cvarTest="ui_about_gametype", hideCvar=["0", "1", "2", "3", "4"])
	power("setfp_teamheal", 270, tr("FP_TEAMHEAL", "Team heal", "Cura em equipe"), tr("FP_TEAMHEAL_D", "Heals nearby teammates.", "Cura os aliados por perto."), y, "lightpowers_team", rsFlow="1 43", **hide)
	y += 43
	power("setfp_powerother", 271, tr("FP_TEAMFORCE", "Team energize", "Energizar equipe"), tr("FP_TEAMFORCE_D", "Gives Force to nearby teammates.", "Dá Força aos aliados por perto."), y, "darkpowers_team", rsFlow="1 43", **hide)
	y += 43 + 20
	section(m, x2, y, w2, tr("FC_SABER", "Lightsaber", "Sabre de luz"), rsFlow="1 0")
	y += 26
	for p in saber:
		power(*p, y, "playersettingforcegroup", rsFlow="1 0")
		y += 43
	detail(m, 236, tr("FC_NOTE_D", "Click a power to raise it, right click to lower it. Powers off on the server stay dim.", "Clique num poder para subir, botão direito para descer. Os desligados no servidor ficam apagados."))
	primary(m, "applyjoin", tr("DONE", "Done", "Pronto"), [SND, 'uiScript setForce "same"', "close " + N["force"], "open " + N["model"]], group="playerforcejoin")
	hints(m, tr("HINTS_FORCE", "Q E:change tab|Click:raise|Right:lower|Esc:back", "Q E:trocar de aba|Clique:subir|Direito:descer|Esc:voltar"))
	return m


# ------------------------------------------------------------------ janelas por cima da tela de servidores
def popup_frame(m, w, h, head, color=None):
	m.props.append("popup")
	background(m, True, "popup")
	x, y = 960 - w / 2, 540 - h / 2
	panel(m, x, y, w, h, head, dark="0.97", color=color)
	return x + 28, y + 84, w - 56


def popup_buttons(m, x, y, w, buttons):
	bx = x + w
	for name, lab, style, cmds in reversed(buttons):
		bw = 220 if style == PRIMARY else round(label_w(lab, "inter-latin-600-normal.ttf", 19) + 60)
		bx -= bw
		m.add(name=name, type=T_BUTTON, style=style, r=(bx, y, bw, 58), text=lab, action=[SND] + cmds)
		bx -= 10


CANCEL = tr("PW_CANCEL", "Cancel", "Cancelar")
DONE = tr("DONE", "Done", "Pronto")
STATUS_COLS = "4 0 60 20  70 250 40  330 240 40  580 220 20"


def popup_menus():
	out = []
	# senha escolhida antes de entrar, e senha pedida pelo servidor
	for name, join in (("password_popmenu", False), ("password_request", True)):
		m = Menu(name, False, "Senha do servidor")
		m.onESC = [ESC, "close " + name]
		m.onOpen = ["setfocus passwordEntry"]
		x, y, w = popup_frame(m, 600, 270, tr("PW_TITLE", "Server password", "Senha do servidor"))
		m.add(name="passwordEntry", type=T_EDIT, style=FIELD, r=(x, y, w, 56), cvar="password", maxChars=24, text=tr("SB_PASSWORD", "Password", "Senha"), action=[SND])
		popup_buttons(m, x, y + 100, w, [("cancel", CANCEL, GHOST, ["close " + name]), ("doneText", tr("SB_JOIN", "Join", "Entrar"), PRIMARY, ["uiscript JoinServer", "close " + name])] if join
					  else [("doneText", DONE, PRIMARY, ["close " + name])])
		out.append(m)
	m = Menu("createfavorite_popmenu", False, "Novo favorito")
	m.onOpen = ["setfocus addressEntry"]
	m.onESC = [ESC, "close createfavorite_popmenu"]
	x, y, w = popup_frame(m, 680, 294, tr("SB_NEWFAV", "New favorite", "Novo favorito"))
	rows(m, x, y - 4, w, [dict(name="addressEntry", type=T_EDIT, cvar="ui_favoriteAddress", maxChars=48, text=tr("FV_ADDRESS", "Address (IP:port)", "Endereço (IP:porta)")),
						  dict(name="nameEntry", type=T_EDIT, cvar="ui_favoriteName", maxChars=32, text=tr("CG_NAME", "Name", "Nome"))])
	popup_buttons(m, x, y + 124, w, [("cancel", CANCEL, GHOST, ["close createfavorite_popmenu"]), ("doneText", tr("FV_ADD", "Add", "Adicionar"), PRIMARY, ["uiScript CreateFavorite", "close createfavorite_popmenu"])])
	out.append(m)
	m = Menu("serverinfo_popmenu", False, "Informações do servidor")
	m.onOpen = ["uiScript ServerStatus"]
	m.onESC = [ESC, "close serverinfo_popmenu"]
	x, y, w = popup_frame(m, 920, 780, tr("SI_TITLE", "Server information", "Informações do servidor"))
	m.add(name="serverinfoList", type=T_LISTBOX, style=LIST, r=(x, y, w, 36 * 16), feeder=0x0d, elementwidth=120, elementheight=36, elementtype=0, columns=STATUS_COLS, raw=["notselectable"])
	popup_buttons(m, x, y + 604, w, [("refresh", tr("SB_REFRESH", "Refresh", "Atualizar"), GHOST, ["uiScript ServerStatus"]), ("doneText", DONE, PRIMARY, ["close serverinfo_popmenu"])])
	out.append(m)
	m = Menu("findplayer_popmenu", False, "Achar jogador")
	m.onOpen = ["uiScript FindPlayer", "setfocus nameEntry"]
	m.onESC = [ESC, "close findplayer_popmenu"]
	x, y, w = popup_frame(m, 960, 836, tr("SB_FIND", "Find player", "Achar jogador"))
	rows(m, x, y - 8, w, [dict(name="nameEntry", type=T_EDIT, cvar="ui_findplayer", maxChars=32, text=tr("FP2_NAME", "Player name", "Nome do jogador"), action=["uiScript FindPlayer"])])
	m.add(name="serverNameList", type=T_LISTBOX, style=LIST, r=(x, y + 56, w, 40 * 5), feeder=0x0e, elementwidth=120, elementheight=40, elementtype=0, columns="1 0 860 60", action=[SND])
	text(m, x + 18, y + 268, w - 36, 26, None, size=18, color=INK + "0.75", name="serversFoundMsg", cvar="ui_playerServersFound")
	m.add(name="serverInfoList", type=T_LISTBOX, style=LIST, r=(x, y + 304, w, 36 * 9), feeder=0x0d, elementwidth=120, elementheight=36, elementtype=0, columns=STATUS_COLS, raw=["notselectable"])
	popup_buttons(m, x, y + 660, w, [("doneText", tr("CLOSE", "Close", "Fechar"), GHOST, ["close findplayer_popmenu"]), ("search", tr("FP2_SEARCH", "Search", "Procurar"), GHOST, ["uiScript FindPlayer"]),
									 ("join", tr("SB_JOIN", "Join", "Entrar"), PRIMARY, ["uiScript FoundPlayerJoinServer"])])
	out.append(m)
	m = Menu("error_popmenu", False, "Erro (ao cair de um servidor, por exemplo)")
	m.onClose = ["uiScript clearError"]
	m.onESC = ["close error_popmenu", "open main"]
	x, y, w = popup_frame(m, 720, 360, tr("ER_TITLE", "Something went wrong", "Algo deu errado"), color=RED)
	text(m, x, y, w, 150, None, color=AMBER, name="errorinfo", cvar="com_errorMessage", autowrapped=True)
	popup_buttons(m, x, y + 190, w, [("exit", "OK", PRIMARY, ['play "sound/misc/nomenu.wav"', "close error_popmenu", "open main"])])
	out.append(m)
	return out


def quit_menu():
	return dialog("quitMenu", tr("Q_TITLE", "Quit Jedi Academy?", "Sair do Jedi Academy?"), tr("Q_BODY", "Your settings are already saved.", "Os seus ajustes já estão salvos."),
				  [(tr("STAY", "Stay", "Ficar"), GHOST, ["close quitMenu", "open main"], None), (tr("NAV_QUIT", "Quit", "Sair"), PRIMARY, ['play "sound/weapons/saber/saberoff"', "uiScript Quit"], RED)],
				  ["close quitMenu", "open main"], False, "Sair do jogo")


def leave_menu():
	return dialog("ingame_leave", tr("L_TITLE", "Leave the game?", "Sair da partida?"), tr("L_BODY", "Go back to the main menu or close Jedi Academy.", "Volte ao menu principal ou feche o Jedi Academy."),
				  [(tr("STAY", "Stay", "Ficar"), GHOST, ["close ingame_leave"], None), (tr("L_QUIT", "Close the game", "Fechar o jogo"), GHOST, ["uiScript Quit"], None),
				   (tr("L_MAIN", "Leave", "Sair"), PRIMARY, ["uiScript leave"], RED)],
				  ["close ingame_leave"], True, "Sair da partida")

# ------------------------------------------------------------------ Cerco (Siege)
def siege_menus():
	"""equipe e classe, objetivos, mensagem de fim e comandos de voz; nomes e scripts do original"""
	out = []
	TITLE_SIEGE = tr("GT_SIEGE", "Siege", "Cerco")
	OBJ = tr("IG_OBJ", "Objectives", "Objetivos")
	# --- equipe e classe
	m = Menu("ingame_siegeclass", False, "Cerco: equipe, classe e objetivos")
	m.props.append("outOfBoundsClick")
	m.onOpen = ['exec "siegeCompleteCvarUpdate"', "uiscript updatesiegeobjgraphics", "uiscript updatesiegeclasscnt 1", "uiscript setteamclassicons"]
	esc = [ESC, "close all", "uiScript closeingame"]
	m.onESC = esc
	background(m, True)
	title(m, TITLE_SIEGE, esc[1:])
	x, w = L, 560
	section(m, x, 190, w, tr("IG_JOIN", "Team", "Equipe"))
	players = tr("TM_COUNT", "players", "jogadores")
	for i, t in enumerate((1, 2)):
		act = [SND, "setcvar ui_holdteam %d" % t, "uiscript updatesiegeclasscnt %d" % t, "uiscript updatesiegecvars", "show feeders"]
		r = (x + i * 285, 222, 275, 84)
		m.add(name="team%d_button" % t, type=T_BUTTON, style=CHOICE, r=r, text="*cg_siegeTeam%dName" % t, rsSub="*ui_tm%d_cnt" % t, rsUnit=players, rsColor=RED if t == 1 else BLUE,
			  rsSel=("ui_holdteam", str(t)), action=act)
		# o jogo chama a acao deste item ao abrir, para mostrar a equipe em que voce ja esta (UI_FindCurrentSiegeTeamClass)
		m.add(name="onteam%d" % t, style=TEXT, r=(x, 0, 1, 1), text="", textscale=1, decoration=True, action=act)
	b = ghost(m, "autoteam", tr("TM_AUTO", "Auto", "Automática"), [SND, 'exec "cmd team free"', "uiScript closeingame"], x, 318, 275)
	ghost(m, "spectator", tr("TM_SPEC", "Spectate", "Assistir"), [SND, "setcvar ui_holdteam 3", 'exec "cmd team s"', "uiScript closeingame"], b, 318, 275)
	section(m, x, 396, w, tr("IG_CLASS", "Class", "Classe"))
	classes = [(tr("SG_ASSAULT", "Assault", "Assalto"), 0, "ui_infantry_cnt"), (tr("SG_HEAVY", "Heavy weapons", "Armas pesadas"), 5, "ui_heavy_cnt"), (tr("SG_DEMO", "Demolitions", "Demolição"), 4, "ui_demo_cnt"),
			   (tr("SG_SCOUT", "Scout", "Batedor"), 1, "ui_vanguard_cnt"), (tr("SG_TECH", "Tech", "Técnico"), 2, "ui_support_cnt"), ("Jedi", 3, "ui_jedi_cnt")]
	for i, (lab, n, cnt) in enumerate(classes):
		m.add(name="class%d_button" % (i + 1), type=T_BUTTON, style=CHOICE, r=(x + (i % 2) * 285, 428 + (i // 2) * 68, 275, 60), text=lab, rsSel=("ui_siege_class", str(n)), cvarTest=cnt, disableCvar=["0"],
			  action=[SND, "setcvar ui_siege_class %d" % n, "uiscript updatesiegecvars", "show feeders"])
	section(m, x, 652, w, tr("SG_VARIANT", "Variant", "Variação"))
	m.add(name="base_class_feed", group="feeders", type=T_LISTBOX, style=IMAGELIST, r=(x - 4, 682, w + 8, 150), feeder=0x24, elementwidth=126, elementheight=126, elementtype=1, raw=["horizontalscroll"], action=[SND])
	# a classe escolhida
	x2, w2 = 720, 560
	section(m, x2, 190, w2, tr("SG_KIT", "Equipment", "Equipamento"))
	for i, (lab, cv) in enumerate(((tr("SG_HEALTH", "Health", "Vida"), "ui_class_health"), (tr("SG_ARMOR", "Armor", "Escudo"), "ui_class_armor"), (tr("SG_SPEED", "Speed", "Velocidade"), "ui_class_speed"))):
		m.add(style=KV, r=(x2, 216 + i * 44, w2, 44), text=lab, cvar=cv, decoration=True)
	for nm, lab, y, fd, scr in (("base_class_weapons_feed", tr("KT_WEAPONS", "Weapons", "Armas"), 372, 0x25, "updatesiegeweapondesc"), ("base_class_inventory_feed", tr("SG_ITEMS", "Items", "Itens"), 500, 0x26, "updatesiegeinventorydesc"),
								("base_class_force_feed", tr("CH_FORCE", "Force", "Força"), 628, 0x27, "updatesiegeforcedesc")):
		text(m, x2, y, w2, 24, lab)
		m.add(name=nm, group="feeders", type=T_LISTBOX, style=IMAGELIST, r=(x2 - 4, y + 28, w2 + 8, 92), feeder=fd, elementwidth=79, elementheight=79, elementtype=1, raw=["horizontalscroll"],
			  action=["uiscript " + scr])
	text(m, x2, 762, w2, 150, None, name="itemdescription", cvar="ui_itemforceinvdesc", autowrapped=True)
	# objetivos da equipe
	x3, w3 = 1344, 480
	section(m, x3, 190, w3, OBJ)
	m.add(name="goals", style=SIEGEGOALS, r=(x3, 220, w3, 640), rsUnit="hold", decoration=True)
	primary(m, "okay", tr("SB_JOIN", "Join", "Entrar"), [SND, "uiScript setsiegeclassandteam", "uiScript closeingame"], DX, 896, DW)
	hints(m, tr("HINTS_CREATE", "LEFT RIGHT:change|Esc:back", "LEFT RIGHT:mudar|Esc:voltar"))
	out.append(m)
	# --- objetivos
	m = Menu("ingame_siegeobjectives", False, "Cerco: objetivos e mapa da missão")
	m.props.append("outOfBoundsClick")
	m.onOpen = ['exec "siegeCvarUpdate"', 'exec "siegeCompleteCvarUpdate"']
	esc = [ESC, "close all", "uiScript closeingame"]
	m.onESC = esc
	background(m, True)
	title(m, OBJ, esc[1:])
	section(m, L, 190, 900, tr("SG_YOURS", "Your team", "A sua equipe"))
	m.add(name="goals", style=SIEGEGOALS, r=(L, 226, 900, 720), rsUnit="mine", decoration=True)
	section(m, 1130, 190, 694, tr("SG_MAP", "Mission map", "Mapa da missão"))
	m.add(name="map", style=SIEGEMAP, r=(1130, 226, 694, 740), decoration=True)
	hints(m, tr("HINTS_BACKGAME", "Esc:back to the game", "Esc:voltar ao jogo"))
	out.append(m)
	# --- mensagem do fim da missão
	m = Menu("siege_popmenu", False, "Cerco: mensagem da missão")
	m.onESC = [ESC, "close siege_popmenu"]
	x, y, w = popup_frame(m, 760, 460, TITLE_SIEGE)
	text(m, x, y, w, 230, None, name="siegeinfo", cvar="cg_siegeMessage", autowrapped=True)
	popup_buttons(m, x, y + 290, w, [("exit", "OK", PRIMARY, ["close siege_popmenu"])])
	out.append(m)
	# --- comandos de voz
	m = Menu("ingame_voicechat", False, "Comandos de voz da equipe")
	m.props.append("outOfBoundsClick")
	groups = [("att", tr("VC_ATT", "Attack", "Atacar"), [("att_primary", tr("VC_ATT1", "Attack the primary objective", "Ataquem o objetivo principal")), ("att_second", tr("VC_ATT2", "Attack the secondary objective", "Ataquem o objetivo secundário")),
														  ("att_attack", tr("VC_ATT3", "Attack this position", "Ataquem esta posição"))]),
			  ("def", tr("VC_DEF", "Defend", "Defender"), [("def_primary", tr("VC_DEF1", "Defend the primary objective", "Defendam o objetivo principal")), ("def_second", tr("VC_DEF2", "Defend the secondary objective", "Defendam o objetivo secundário")),
														   ("def_position", tr("VC_DEF3", "Defend this position", "Defendam esta posição")), ("def_guns", tr("VC_DEF4", "Defend the guns", "Defendam os canhões"))]),
			  ("req", tr("VC_REQ", "Ask", "Pedir"), [("req_assist", tr("VC_REQ1", "Need help", "Preciso de ajuda")), ("req_medic", tr("VC_REQ2", "Need a medic", "Preciso de um médico")), ("req_sup", tr("VC_REQ3", "Need supplies", "Preciso de suprimentos")),
													 ("req_tech", tr("VC_REQ4", "Need a tech", "Preciso de um técnico")), ("req_hvy", tr("VC_REQ5", "Need heavy weapons", "Preciso de armas pesadas")), ("req_demo", tr("VC_REQ6", "Need demolitions", "Preciso de demolição"))]),
			  ("rep", tr("VC_REP", "Answer", "Responder"), [("reply_yes", tr("YES", "Yes", "Sim")), ("reply_no", tr("NO", "No", "Não")), ("reply_coming", tr("VC_REP3", "On my way", "Estou indo")), ("reply_go", tr("VC_REP4", "Go", "Vá")),
															("reply_stay", tr("VC_REP5", "Stay there", "Fique aí"))]),
			  ("spot", tr("VC_SPOT", "Spotted", "Avistei"), [("spot_defenses", tr("VC_SPOT1", "Defenses ahead", "Defesas à frente")), ("spot_troops", tr("VC_SPOT2", "Troops", "Tropas")), ("spot_sniper", tr("VC_SPOT3", "Sniper", "Atirador")),
															  ("spot_emplaced", tr("VC_SPOT4", "Gun emplacement", "Canhão fixo"))]),
			  ("tac", tr("VC_TAC", "Tactics", "Tática"), [("tac_cover", tr("VC_TAC1", "Cover me", "Me dê cobertura")), ("tac_hold", tr("VC_TAC2", "Hold the position", "Segurem a posição")), ("tac_follow", tr("VC_TAC3", "Follow me", "Sigam-me")),
														   ("tac_fallback", tr("VC_TAC4", "Fall back", "Recuem")), ("tac_together", tr("VC_TAC5", "Stick together", "Fiquem juntos")), ("tac_split", tr("VC_TAC6", "Split up", "Separem-se"))])]
	names = [g + "_grp" for g, _, _ in groups]
	m.onOpen = ["hide " + n for n in names] + ["show att_grp"]
	m.onESC = [ESC, "close all", "uiScript closeingame"]
	x, y, w = L, 190, 760
	panel(m, x, y, w, 560, tr("IG_VOICE", "Voice commands", "Comandos de voz"), dark="0.95", fit=True)
	segments(m, x + 28, y + 82, w - 56, [(g, lab, dict(rsGroupSel=g + "_grp", action=[SND] + ["hide " + n for n in names if n != g + "_grp"] + ["show %s_grp" % g])) for g, lab, _ in groups], prefix="tab", weights=[0.95, 1.1, 0.85, 1.25, 0.95, 0.9])
	for g, _, cmds in groups:
		for i, (cmd, lab) in enumerate(cmds):
			m.add(name="%s_%02d" % (g, i + 1), group=g + "_grp", visible=1 if g == "att" else 0, type=T_BUTTON, style=CHOICE, r=(x + 28, y + 146 + i * 64, w - 56, 56), text=lab,
				  action=[SND, 'exec "voice_cmd %s"' % cmd, "close all", "uiScript closeingame"])
	hints(m, tr("HINTS_VOICE", "Q E:change tab|Enter:say|Esc:back", "Q E:trocar de aba|Enter:falar|Esc:voltar"))
	out.append(m)
	return out

# ------------------------------------------------------------------ textos usados pelo código (ui_rs_paint.c e cg_resolve_load.c)
tr("SB_ALLGAMES", "All games", "Todos os jogos")
tr("SB_ALLMODES", "All modes", "Todos os modos")
tr("SB_ALLWEAPONS", "All", "Todas")
tr("SB_LOCKED", "password", "senha")
tr("CUSTOM", "Custom", "Personalizado")
tr("SB_OF", "%i of %i", "%i de %i")
tr("SB_OF_S", "%s of %s", "%s de %s")
tr("SB_SRC_LAN", "Local network", "Rede local")
tr("SB_SRC_NET", "Internet", "Internet")
tr("SB_SRC_FAV", "Favorites", "Favoritos")
tr("SB_FORCELIM", "Restricted", "Limitada")
tr("SB_REFRESHING", "asking %i servers", "consultando %i servidores")
tr("SB_COUNT", "%i of %i with these filters", "%i de %i com estes filtros")
tr("SB_PLAYERS", "Players", "Jogadores")
tr("SB_MODE", "Mode", "Modo")
tr("G_WEAPONS", "Weapons", "Armas")
tr("FV_ADDR", "Address", "Endereço")
tr("UNBOUND", "empty", "vazia")
tr("PRESS", "press...", "aperte...")
tr("PV_BLOCK", "Block", "Bloqueio")
tr("FC_COST", "Cost in points", "Custo em pontos")
tr("FC_LEVEL", "Level %i", "Nível %i")
tr("FC_LIGHT", "Light side", "Lado da Luz")
tr("FC_DARK", "Dark side", "Lado Sombrio")
tr("FC_JEDI", "Jedi", "Jedi")
tr("FC_NONJEDI", "Non-Jedi", "Não Jedi")
tr("VT_TITLE", "Vote", "Votação")
tr("VT_NONE", "No vote right now", "Nenhuma votação agora")
tr("VT_NYES", "%i yes", "%i sim")
tr("VT_NNO", "%i no", "%i não")
tr("SI_PLAYERS", "%i of %i players", "%i de %i jogadores")
tr("SI_PERSEC", "%s per second", "%s por segundo")
tr("SG_DONE", "done", "cumprido")
tr("SG_NONE", "Choose a team to see its objectives.", "Escolha uma equipe para ver os objetivos.")
tr("LD_DOWNLOADING", "Downloading from the server", "Baixando do servidor")
tr("LD_LEFT", "%i s left", "faltam %i s")
tr("SKILL_1", "Initiate", "Iniciado")
tr("SKILL_2", "Padawan", "Padawan")
tr("SKILL_3", "Jedi", "Jedi")
tr("SKILL_4", "Jedi Knight", "Cavaleiro Jedi")
tr("SKILL_5", "Jedi Master", "Mestre Jedi")
tr("TC_RED", "Red", "Vermelha")
tr("TC_BLUE", "Blue", "Azul")
tr("TC_DEFAULT", "Default", "Padrão")
tr("CG_CLOSED", "Closed", "Fechada")
tr("CG_OPEN", "Open", "Aberta")
tr("CG_HUMAN", "Human", "Humano")
tr("CG_BOT", "Bot", "Bot")
# placar (TAB)
tr("SC_NAME", "Player", "Jogador")
tr("SC_SCORE", "Points", "Pontos")
tr("SC_WL", "W / L", "V / D")
tr("SC_READY", "ready", "pronto")
tr("SC_SPECTATORS", "Spectators", "Espectadores")
tr("SC_RED", "Red team", "Equipe vermelha")
tr("SC_BLUE", "Blue team", "Equipe azul")
tr("SC_REDLEADS", "Red team leads", "A equipe vermelha lidera")
tr("SC_BLUELEADS", "Blue team leads", "A equipe azul lidera")
tr("SC_TIED", "Tied at %i", "Empate em %i")
tr("SC_DUELWIN", "%s^7 wins the duel", "%s^7 venceu o duelo")
tr("SC_KILLEDBY", "Defeated by", "Derrotado por")
tr("SC_SIEGE1", "Team 1 wins", "A equipe 1 venceu")
tr("SC_SIEGE2", "Team 2 wins", "A equipe 2 venceu")

# ------------------------------------------------------------------ listas e textos
MAIN_FILES = ["main", "servers", "popups", "create", "character", "demos", "settings", "resolve", "quit"]
GAME_FILES = ["ingame", "ingame_team", "ingame_char", "ingame_settings", "resolve", "server", "leave", "siege"]


def write_lists():
	for fname, files, comment in (("menus.txt", MAIN_FILES, "Menus do menu principal."), ("ingame.txt", GAME_FILES, "Menus dentro do jogo.")):
		o = ["// RESOLVE: gerado por resolve-assets/gen_ui.py. " + comment, "{"] + ['\tloadMenu { "ui/rs/%s.menu" }' % f for f in files] + ["}"]
		with open(os.path.join(OUT, fname), "wb") as fh:
			fh.write(("\n".join(o) + "\n").replace("\n", "\r\n").encode("ascii"))


def write_strings():
	o = ["# RESOLVE: gerado por resolve-assets/gen_ui.py. CHAVE<tab>inglês<tab>português (Latin-1)."]
	for k in sorted(S):
		en, pt = S[k]
		if any("\t" in t or "\n" in t for t in (en, pt)):
			raise SystemExit("tabulação ou quebra em " + k)
		o.append("%s\t%s\t%s" % (k, en, pt))
	with open(os.path.join(OUT, "strings.txt"), "wb") as f:
		f.write(("\n".join(o) + "\n").replace("\n", "\r\n").encode("latin-1"))


def main():
	write_menu("main.menu", [main_menu()], assets=True)
	write_menu("settings.menu", [settings_menu("setup_menu", False, "video"), settings_menu("controlsMenu", False, "keys")])
	write_menu("ingame.menu", [ingame_menu(), camera_menu()], assets=True)
	write_menu("ingame_settings.menu", [settings_menu("ingame_setup", True, "video"), settings_menu("ingame_controls", True, "keys")])
	write_menu("resolve.menu", [resolve_menu()])
	write_menu("servers.menu", [servers_menu()])
	write_menu("server.menu", [server_menu()])
	write_menu("create.menu", [create_menu(), advanced_menu(), quick_menu()])
	write_menu("popups.menu", popup_menus())
	write_menu("character.menu", [player_menu(), player2_menu(), saber_menu(), profile_menu()])
	write_menu("ingame_char.menu", [player_menu(CHAR_GAME), player2_menu(CHAR_GAME), saber_menu(CHAR_GAME), force_menu(), profile_menu(CHAR_GAME)])
	write_menu("demos.menu", [demos_menu()])
	write_menu("ingame_team.menu", [team_menu(), vote_menu(), callvote_menu(), addbot_menu()])
	write_menu("quit.menu", [quit_menu()])
	write_menu("leave.menu", [leave_menu()])
	write_menu("siege.menu", siege_menus())
	write_lists()
	write_strings()
	print("menus e %d textos gerados em %s" % (len(S), OUT))


if __name__ == "__main__":
	main()
