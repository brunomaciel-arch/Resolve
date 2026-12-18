#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: gera os menus da interface nova (ui/rs/*.menu), as listas de menus e os textos
em inglês e português (ui/rs/strings.txt).

Os menus só dizem onde fica cada coisa e o que ela faz; o desenho é do código
(codemp/ui/ui_rs.c, palavra-chave rsStyle). Coordenadas em 854x480 (16:9): o jogo
converte ao carregar, prendendo cada item à esquerda, ao centro, à direita ou esticando.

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
LIST, COLHEAD, BROWSERINFO, STATUS = range(26, 30)
STYLE_NAMES = {1: "NAV", 2: "TAB", 3: "ROW", 4: "PRIMARY", 5: "GHOST", 6: "SECTION", 7: "TEXT", 8: "PANEL", 9: "LINE",
			   10: "DIAMOND", 11: "EMBLEM", 12: "BG", 13: "HINTS", 14: "CAT", 16: "CARD", 17: "SEGMENT", 18: "DETAIL",
			   19: "CAPTION", 20: "SCRIM", 21: "KV", 22: "WORDMARK", 23: "PLAYERCARD", 24: "SERVERINFO", 25: "TITLE",
			   26: "LIST", 27: "COLHEAD", 28: "BROWSERINFO", 29: "STATUS"}
LEFT, CENTER, RIGHT, STRETCH = 0, 0.5, 1, 2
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


# textos usados pelo código (ui_rs.c)
tr("ON", "On", "Ligado")
tr("OFF", "Off", "Desligado")
tr("KEYS", "Keys", "Teclas")
tr("CONSOLE", "Console", "Console")
tr("BACK", "Back", "Voltar")
tr("TAGLINE", "Resolve  \u00b7  timed saber combat", "Resolve  \u00b7  combate por tempo")
tr("DETAIL_EMPTY", "Point at an option to see what it does.", "Aponte para uma opção para ver o que ela faz.")
tr("SI_RULES", "Resolve rules on this server", "Regras do Resolve neste servidor")
tr("SI_PERFECT", "Perfect block window", "Janela do bloqueio perfeito")
tr("SI_NORMAL", "Normal block up to", "Bloqueio normal até")
tr("SI_DECAY", "Posture recovery", "Recuperação da postura")
tr("SI_BREAK", "Posture break", "Postura quebrada")
tr("SI_OFF", "This server is not running Resolve.", "Este servidor não usa o Resolve.")
# telas de carregamento (ui_rs.c: conexão; cg_resolve_load.c usa a mesma lista de dicas)
tr("LD_STARTING", "Starting", "Iniciando")
tr("LD_CONNECTING", "Connecting", "Conectando")
tr("LD_TO", "to %s", "a %s")
tr("LD_LOCAL", "Local game", "Partida local")
tr("LD_AWAIT_CONN", "Waiting for the server", "Esperando o servidor")
tr("LD_AWAIT_CHAL", "Waiting for the challenge", "Esperando o desafio")
tr("LD_GAMESTATE", "Receiving the game state", "Recebendo o estado da partida")
tr("LD_ATTEMPT", "attempt %i", "tentativa %i")
tr("LD_TIP", "Tip", "Dica")
tr("LD_ESC", "Cancel", "Cancelar")
tr("LD_LOADING", "Loading", "Carregando")
tr("LD_KILLS", "Kill limit", "Limite de abates")
tr("LD_TIMELIMIT", "Time limit", "Tempo")
tr("LD_MIN", "%i min", "%i min")
tr("LD_CAPS", "Capture limit", "Limite de capturas")
tr("LD_WINS", "Win limit", "Limite de vitórias")
tr("LD_FORCE", "Force", "Força")
tr("LD_SABERONLY", "Sabers only", "Só sabres")
tr("LD_NOFORCE", "No Force powers", "Sem poderes da Força")
tr("LD_CHEATS", "Cheats enabled", "Trapaças ligadas")
tr("LD_PURE", "Pure server", "Servidor puro")
tr("LD_TEAMFORCE", "Force-based teams", "Equipes por lado da Força")
tr("LD_WAITSNAP", "Waiting for the first snapshot", "Esperando o primeiro quadro")
for k, en, pt in (("FFA", "Free for all", "Todos contra todos"), ("HOLOCRON", "Holocron", "Holocron"), ("JEDIMASTER", "Jedi Master", "Mestre Jedi"),
				  ("DUEL", "Duel", "Duelo"), ("POWERDUEL", "Power duel", "Duelo de poder"), ("SINGLE", "Single player", "Um jogador"),
				  ("TEAM", "Team FFA", "Equipes"), ("SIEGE", "Siege", "Cerco"), ("CTF", "Capture the flag", "Capture a bandeira"),
				  ("CTY", "Capture the Ysalamiri", "Capture o Ysalamiri")):
	tr("GT_" + k, en, pt)
for k, en, pt in (("FFA", "Defeat your enemies to score points.", "Derrote os adversários para marcar pontos."),
				  ("HOLOCRON", "Collect Holocrons to gain their Force powers.", "Pegue Holocrons para ganhar os poderes da Força deles."),
				  ("JEDIMASTER", "Take the Jedi Master's saber to become the Jedi Master.", "Pegue o sabre do Mestre Jedi para se tornar o Mestre."),
				  ("DUEL", "One on one. The winner stays, the loser waits in line.", "Um contra um. Quem vence fica; quem perde volta para a fila."),
				  ("POWERDUEL", "One strong duelist against two weaker ones.", "Um duelista forte contra dois mais fracos."),
				  ("TEAM", "Score points for your team by defeating the other team.", "Marque pontos para a sua equipe derrotando a outra."),
				  ("SIEGE", "Complete the objectives, or stop the other team from doing it.", "Cumpra os objetivos ou impeça a outra equipe."),
				  ("CTF", "Bring the enemy flag to your base while yours is home.", "Leve a bandeira inimiga até a sua base com a sua em casa."),
				  ("CTY", "Carry the Ysalamiri to your base. While holding it you have no Force.", "Leve o Ysalamiri até a sua base. Com ele você fica sem Força.")):
	tr("RULES_" + k, en, pt)
for i, (en, pt) in enumerate((("Uninitiated", "Não iniciado"), ("Initiate", "Iniciado"), ("Padawan", "Padawan"), ("Jedi", "Jedi"),
							   ("Jedi Adept", "Jedi Adepto"), ("Jedi Guardian", "Jedi Guardião"), ("Jedi Knight", "Cavaleiro Jedi"),
							   ("Jedi Master", "Mestre Jedi"))):
	tr("FM_%d" % i, en, pt)
TIPS = [
	("Hold block just before the hit lands: within 150 ms it is a PERFECT block.",
	 "Segure o bloqueio logo antes do golpe chegar: até 150 ms é um bloqueio PERFEITO."),
	("Only the defender's Posture fills. Attacking is free; being blocked perfectly is not.",
	 "Só a Postura de quem defende enche. Atacar é de graça; levar um perfeito, não."),
	("Holding the guard too long turns it BAD: half the damage gets through.",
	 "Segurar a guarda tempo demais vira RUIM: metade do dano passa."),
	("A full Posture bar breaks your guard for 3 seconds. The next hit is a DECISIVE BLOW.",
	 "Barra de Postura cheia quebra a guarda por 3 segundos. O próximo golpe é DECISIVO."),
	("After a PERFECT block you have 0.6 s to counter for 25% more damage.",
	 "Depois de um PERFEITO você tem 0,6 s para contra-atacar com 25% a mais."),
	("Quick attack: in guard, press and hold attack, then let go of block. The swing skips its wind-up.",
	 "Ataque rápido: na guarda, segure o ataque e solte o bloqueio. O golpe sai sem preparação."),
	("Standing still or walking slowly in guard is a HEAVY guard: blocks cost half the Posture.",
	 "Parado ou andando devagar na guarda é GUARDA PESADA: os bloqueios custam metade da Postura."),
	("Special moves go through any guard, but leave the attacker open for a second. Punish them.",
	 "Golpes especiais passam pela guarda, mas deixam quem usou aberto por 1 segundo. Puna."),
	("Feint: press the saber key in the first 0.6 s of a swing to cancel it. Bots fall for it.",
	 "Finta: aperte a tecla do sabre nos primeiros 0,6 s do golpe para cancelar. Os bots caem."),
	("A PERFECT block against someone above 80 Posture tears the saber out of their hands.",
	 "Um PERFEITO contra quem está acima de 80 de Postura arranca o sabre da mão dele."),
	("Press F7 (or /rs_menu) anytime for keys, HUD, rule presets and bot difficulty.",
	 "Aperte F7 (ou /rs_menu) a qualquer hora: teclas, HUD, presets de regras e bots."),
	("Your guard covers 240 degrees in front. Hits from behind always land.",
	 "A guarda cobre 240 graus à frente. Golpes pelas costas sempre acertam."),
]
for i, (en, pt) in enumerate(TIPS):
	tr("TIP_%d" % (i + 1), en, pt)

# ------------------------------------------------------------------ medidas de texto (para larguras fixas)
_fonts = {}


def text_w(text, font, em, track=0.0):
	"""largura do texto em unidades de altura (canvas 854x480), pela fonte real"""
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
ORDER = ["name", "group", "type", "rect", "rsStyle", "rsAnchor", "text", "font", "textscale", "textalign",
		 "forecolor", "cvar", "cvarFloat", "cvarFloatList", "cvarStrList", "maxChars", "maxPaintChars",
		 "rsSub", "rsSel", "rsGroupSel", "rsUnit", "rsColor", "descText", "autowrapped", "cvarTest", "showCvar", "hideCvar",
		 "disableCvar", "enableCvar", "ownerdraw", "ownerdrawFlag", "feeder", "elementwidth", "elementheight", "elementtype",
		 "columns", "border", "decoration", "visible", "action", "doubleClick", "mouseEnter", "mouseExit"]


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
		o.append("\trsWide\t\t\t1\t\t// RESOLVE: desenhado para 854x480 (ui_rs.c)")
		if self.full:
			o.append('\tbackground\t\t"gfx/rs/ink"')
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
		elif k == "rsSel":
			o.append('\t\trsSel\t\t\t"%s" "%s"' % v)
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


# ------------------------------------------------------------------ peças comuns
def background(m, live):
	m.add(name="rs_bg", style=SCRIM if live else BG, r=(0, 0, 854, 480), rsAnchor=STRETCH, decoration=True)


def hints(m, text):
	m.add(name="rs_hints", style=HINTS, r=(300, 446, 514, 16), rsAnchor=RIGHT, text=text, decoration=True)


def title(m, text, back, esc_cmds, sub=None):
	m.add(name="rs_title", style=TITLE, type=T_BUTTON, r=(40, 22, 520, 24), text=text, rsSub=back, descText=sub,
		  action=[SND] + esc_cmds)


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


# ------------------------------------------------------------------ menu principal
def main_menu():
	m = Menu("main", True, "Menu principal")
	m.onOpen = ['exec "music music/t2_dpred/ImpBaseB_Action"']
	m.onESC = ['play "sound/interface/esc.wav"', "close all", "open quitMenu"]
	background(m, False)
	m.add(name="wordmark", style=WORDMARK, r=(46, 34, 320, 44), decoration=True)
	nav = [
		("servers", tr("NAV_SERVERS", "Servers", "Servidores"),
		 tr("NAV_SERVERS_D", "Find a server on the internet or your network and join it.", "Encontre um servidor na internet ou na sua rede e entre."),
		 ["close all", "open joinserver"]),
		("create", tr("NAV_CREATE", "Create game", "Criar partida"),
		 tr("NAV_CREATE_D", "Host your own game: map, mode, rules and bots.", "Crie a sua partida: mapa, modo, regras e bots."),
		 ["close all", "open createserver"]),
		("quick", tr("NAV_QUICK", "Quick game", "Jogo rápido"),
		 tr("NAV_QUICK_D", "Pick a map and jump in against bots right away.", "Escolha um mapa e jogue contra bots na hora."),
		 ["close all", "open quickgame"]),
		("profile", tr("NAV_PROFILE", "Character", "Personagem"),
		 tr("NAV_PROFILE_D", "Name, model, colors, saber and Force powers.", "Nome, modelo, cores, sabre e poderes da Força."),
		 ["close all", "open playerMenu"]),
		("settings", tr("NAV_SETTINGS", "Settings", "Configurações"),
		 tr("NAV_SETTINGS_D", "Display, graphics, sound, mouse, keys and interface.", "Tela, gráficos, som, mouse, teclas e interface."),
		 ["close all", "open setup_menu"]),
		("resolve", tr("NAV_RESOLVE", "Resolve", "Resolve"),
		 tr("NAV_RESOLVE_D", "Combat rules, HUD, bots and the Resolve keys.", "Regras do combate, HUD, bots e as teclas do Resolve."),
		 ["close all", "open resolve"]),
		("demos", tr("NAV_DEMOS", "Demos", "Demos"),
		 tr("NAV_DEMOS_D", "Watch recorded games.", "Assista a partidas gravadas."),
		 ["close all", "open demo"]),
		("quit", tr("NAV_QUIT", "Quit", "Sair"),
		 tr("NAV_QUIT_D", "Close Jedi Academy.", "Fechar o Jedi Academy."),
		 ['play "sound/weapons/saber/saberoff"', "close all", "open quitMenu"]),
	]
	y = 120
	for i, (nm, label, desc, act) in enumerate(nav):
		kw = dict(name="nav_" + nm, type=T_BUTTON, style=NAV, r=(70, y, 230, 28), text=label, descText=desc,
				  action=[SND] + act if nm != "quit" else act)
		if nm == "quit":
			kw["rsColor"] = RED
		m.add(**kw)
		y += 28 if i < len(nav) - 2 else 38
	m.add(name="caption", style=CAPTION, r=(70, 366, 280, 36), decoration=True)
	m.add(name="player", style=PLAYERCARD, r=(46, 414, 240, 34), decoration=True)
	m.add(name="version", style=TEXT, r=(46, 452, 240, 12), text="*ui_rsVersion", font=F_MONO, textscale=0.6,
		  forecolor="0.949 0.965 0.98 0.35", decoration=True)
	# idioma (canto de cima, à direita)
	m.add(name="lang_lbl", style=TEXT, r=(620, 36, 110, 16), text=tr("LANGUAGE", "Language", "Idioma"), font=F_TEXT,
		  textscale=0.7, textalign=2, forecolor="0.949 0.965 0.98 0.5", decoration=True)
	m.add(name="lang_en", type=T_BUTTON, style=SEGMENT, r=(738, 34, 32, 18), rsAnchor=RIGHT, text="EN",
		  rsSel=("ui_rsLang", "en"), action=[SND, "setcvar ui_rsLang en"])
	m.add(name="lang_pt", type=T_BUTTON, style=SEGMENT, r=(774, 34, 32, 18), rsAnchor=RIGHT, text="PT",
		  rsSel=("ui_rsLang", "pt"), action=[SND, "setcvar ui_rsLang pt"])
	m.items[-3]["rsAnchor"] = RIGHT
	# coluna da direita: estado do Resolve
	x, w = 590, 216
	m.add(name="st_sec", style=SECTION, r=(x, 120, w, 14), rsAnchor=RIGHT, text=tr("MAIN_STATUS", "Resolve rules", "Regras do Resolve"), decoration=True)
	preset = [(tr("PRESET_TRAIN", "Training", "Treino"), 1), (tr("PRESET_STD", "Standard", "Padrão"), 2), (tr("PRESET_HARD", "Hardcore", "Hardcore"), 3)]
	bots = [(tr("BOTS_ADDBOT", "/addbot level", "nível do /addbot"), 0), (tr("BOTS_1", "Apprentice", "Aprendiz"), 1),
			(tr("BOTS_2", "Knight", "Cavaleiro"), 2), (tr("BOTS_3", "Master", "Mestre"), 3)]
	hud = [(tr("HUD_0", "JKA + center bar", "JKA + barra central"), 0), (tr("HUD_1", "Full", "Completa"), 1),
		   (tr("HUD_2", "Full + center bar", "Completa + barra central"), 2)]
	rows = [
		dict(text=tr("ST_PRESET", "Rules", "Regras"), type=T_MULTI, cvar="ui_rsPreset", cvarFloatList=preset, rsColor=AMBER),
		dict(text=tr("ST_PERFECT", "Perfect block", "Bloqueio perfeito"), cvar="rs_pbWindow", rsUnit="ms"),
		dict(text=tr("ST_BOTS", "Bots", "Bots"), type=T_MULTI, cvar="rs_botSkill", cvarFloatList=bots),
		dict(text=tr("ST_HUD", "HUD", "HUD"), type=T_MULTI, cvar="rs_hudStyle", cvarFloatList=hud),
	]
	y = 140
	for i, rw in enumerate(rows):
		m.add(name="st_%d" % i, style=KV, r=(x, y, w, 20), rsAnchor=RIGHT, decoration=True, **rw)
		y += 21
	m.add(name="new_sec", style=SECTION, r=(x, 246, w, 14), rsAnchor=RIGHT, text=tr("MAIN_NEW", "New in this version", "Novidades desta versão"), decoration=True)
	news = [tr("NEWS_1", "New interface: sharp at any resolution, in English and Portuguese.",
			   "Interface nova: nítida em qualquer resolução, em inglês e português."),
			tr("NEWS_2", "Resolve tab in the keys: block, kick, feint and the Resolve menu.",
			   "Aba Resolve nas teclas: bloqueio, chute, finta e o menu do Resolve."),
			tr("NEWS_3", "Bots defend with timing according to their level.",
			   "Bots defendem no tempo, conforme o nível.")]
	y = 266
	for i, n in enumerate(news):
		m.add(name="news_%d" % i, style=DIAMOND, r=(x, y + 4, 5, 5), rsAnchor=RIGHT, forecolor="0.247 0.878 1 1", decoration=True)
		m.add(name="newst_%d" % i, style=TEXT, r=(x + 10, y - 2, w - 10, 26), rsAnchor=RIGHT, text=n, font=F_TEXT,
			  textscale=0.68, forecolor="0.949 0.965 0.98 0.7", decoration=True, autowrapped=True)
		y += 28
	m.add(name="go", type=T_BUTTON, style=PRIMARY, r=(x, 362, 120, 22), rsAnchor=RIGHT,
		  text=tr("PLAY_NOW", "Play", "Jogar"),
		  descText=tr("PLAY_NOW_D", "Host a game with the current rules.", "Crie uma partida com as regras atuais."),
		  action=[SND, "close all", "open createserver"])
	hints(m, tr("HINTS_MAIN", "UP DOWN:choose|Enter:open|F7:Resolve menu", "UP DOWN:escolher|Enter:abrir|F7:menu do Resolve"))
	return m


# ------------------------------------------------------------------ menu dentro do jogo
def ingame_menu():
	m = Menu("ingame", False, "Menu dentro do jogo (Esc)")
	m.props.append("outOfBoundsClick")
	m.onOpen = ["uiScript setBotButton"]
	m.onESC = ['play "sound/interface/esc.wav"', "uiScript closeingame"]
	background(m, True)
	m.add(name="wordmark", style=WORDMARK, r=(46, 34, 320, 44), decoration=True)
	nonsiege = ["0", "1", "2", "3", "4", "5", "6", "8"]
	nav = [
		dict(name="resume", text=tr("IG_RESUME", "Resume", "Voltar ao jogo"),
			 descText=tr("IG_RESUME_D", "Close the menu and keep playing. Esc does the same.", "Fecha o menu e continua o jogo. O Esc faz o mesmo."),
			 action=[SND, "uiScript closeingame"]),
		dict(name="join", text=tr("IG_JOIN", "Team", "Equipe"),
			 descText=tr("IG_JOIN_D", "Join the game, pick a team or spectate.", "Entre no jogo, escolha a equipe ou assista."),
			 action=[SND, "open ingame_join"], cvarTest="g_gametype", showCvar=nonsiege, slot=1),
		dict(name="class", text=tr("IG_CLASS", "Class", "Classe"),
			 descText=tr("IG_CLASS_D", "Pick your Siege team and class.", "Escolha a equipe e a classe do Siege."),
			 action=[SND, "open ingame_siegeclass"], cvarTest="g_gametype", showCvar=["7"], slot=1),
		dict(name="player", text=tr("IG_PLAYER", "Character", "Personagem"),
			 descText=tr("IG_PLAYER_D", "Name, model, saber and Force powers.", "Nome, modelo, sabre e poderes da Força."),
			 action=[SND, "open ingame_player"], cvarTest="g_gametype", showCvar=nonsiege, slot=2),
		dict(name="objectives", text=tr("IG_OBJ", "Objectives", "Objetivos"),
			 descText=tr("IG_OBJ_D", "Siege objectives for your team.", "Objetivos do Siege da sua equipe."),
			 action=[SND, "open ingame_objectives"], cvarTest="g_gametype", showCvar=["7"], slot=2),
		dict(name="controls", text=tr("IG_KEYS", "Keys", "Teclas"),
			 descText=tr("IG_KEYS_D", "Change any key, including the Resolve keys.", "Troque qualquer tecla, inclusive as do Resolve."),
			 action=[SND, "open ingame_controls"]),
		dict(name="setup", text=tr("IG_SETTINGS", "Settings", "Configurações"),
			 descText=tr("NAV_SETTINGS_D", "Display, graphics, sound, mouse, keys and interface.", "Tela, gráficos, som, mouse, teclas e interface."),
			 action=[SND, "open ingame_setup"]),
		dict(name="resolve", text=tr("NAV_RESOLVE", "Resolve", "Resolve"),
			 descText=tr("NAV_RESOLVE_D", "Combat rules, HUD, bots and the Resolve keys.", "Regras do combate, HUD, bots e as teclas do Resolve."),
			 action=[SND, "close ingame", "open resolve"]),
		dict(name="vote", text=tr("IG_VOTE", "Vote", "Votar"),
			 descText=tr("IG_VOTE_D", "Vote yes or no on the current vote.", "Vote sim ou não na votação aberta."),
			 action=[SND, "open ingame_vote"], cvarTest="ui_singleplayeractive", disableCvar=["1"]),
		dict(name="callvote", text=tr("IG_CALLVOTE", "Call a vote", "Pedir votação"),
			 descText=tr("IG_CALLVOTE_D", "Ask the players to change map, mode or limits, or to kick someone.", "Peça aos jogadores para trocar mapa, modo ou limites, ou expulsar alguém."),
			 action=[SND, "open ingame_callvote"], cvarTest="ui_singleplayeractive", disableCvar=["1"]),
		dict(name="addbot", text=tr("IG_BOTS", "Add bot", "Adicionar bot"),
			 descText=tr("IG_BOTS_D", "Only on your own server.", "Só no seu próprio servidor."),
			 action=[SND, "open ingame_addbot"], cvarTest="sv_running", disableCvar=["0"]),
		dict(name="chat", text=tr("IG_VOICE", "Voice commands", "Comandos de voz"),
			 descText=tr("IG_VOICE_D", "Siege voice commands.", "Comandos de voz do Siege."),
			 action=[SND, "open ingame_voicechat"], cvarTest="g_gametype", showCvar=["7"]),
		dict(name="leave", text=tr("IG_LEAVE", "Leave game", "Sair da partida"),
			 descText=tr("IG_LEAVE_D", "Go back to the main menu or quit the game.", "Volte ao menu principal ou feche o jogo."),
			 action=[SND, "open ingame_leave"], rsColor=RED),
	]
	y = 104
	slot_y = {}
	for it in nav:
		s = it.pop("slot", None)
		if s is not None and s in slot_y:
			yy = slot_y[s]
		else:
			yy = y
			y += 25
			if s is not None:
				slot_y[s] = yy
		m.add(type=T_BUTTON, style=NAV, r=(70, yy, 230, 25), textscale=0.47, **it)
	m.add(name="caption", style=CAPTION, r=(70, 412, 280, 36), decoration=True)
	m.add(name="server", style=SERVERINFO, r=(590, 104, 216, 200), rsAnchor=RIGHT, decoration=True)
	hints(m, tr("HINTS_INGAME", "UP DOWN:choose|Enter:open|Esc:resume", "UP DOWN:escolher|Enter:abrir|Esc:voltar ao jogo"))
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
			B("+speed", "WALK", "Walk / run", "Andar / correr", "Held: switches between walking and running. Walking slowly also gives Resolve's heavy guard.",
			  "Segurando: troca entre andar e correr. Andar devagar também dá a guarda pesada do Resolve."),
			B("+strafe", "STRAFE", "Sidestep / turn", "Andar de lado / virar", "Held: turning keys step sideways.", "Segurando: as teclas de virar andam de lado."),
			B("+moveup", "JUMP", "Jump", "Pular", "Jumps. Hold for a Force jump.", "Pula. Segure para o pulo da Força."),
			B("+movedown", "CROUCH", "Crouch", "Agachar", "Crouches; with a direction, rolls.", "Agacha; com uma direção, rola."),
		]),
		("keys_action", tr("KT_ACTION", "Combat", "Combate"), [
			B("+attack", "ATTACK", "Attack", "Atacar", "Swings the saber or fires the weapon.", "Golpeia com o sabre ou atira com a arma."),
			B("+altattack", "ALT", "Alternate attack", "Ataque alternativo", "Staff style with a direction: kick. Other styles: throws the saber.",
			  "Estilo bastão com uma direção: chute. Outros estilos: arremessa o sabre."),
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
			B("weapon 1", "W1", "Lightsaber", "Sabre de luz", "Draws the saber; with it drawn, turns it on and off. In Resolve, pressing it while a swing winds up is a feint.",
			  "Saca o sabre; com ele na mão, liga e desliga. No Resolve, apertar durante a preparação do golpe é uma finta."),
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
		("keys_force1", tr("KT_FORCE1", "Force 1", "Força 1"), [
			B("force_throw", "PUSH", "Push", "Empurrar", "Force Push. In Resolve it only knocks down when posture is high.",
			  "Empurrão da Força. No Resolve, só derruba com a postura alta."),
			B("force_pull", "PULL", "Pull", "Puxar", "Force Pull. In Resolve it only knocks down when posture is high.",
			  "Puxão da Força. No Resolve, só derruba com a postura alta."),
			B("force_speed", "SPEED", "Speed", "Velocidade", "Force Speed.", "Velocidade da Força."),
			B("force_seeing", "SIGHT", "Sight", "Visão", "Force Sight.", "Visão da Força."),
			B("+useforce", "USEF", "Use Force power", "Usar poder da Força", "Uses the selected Force power.", "Usa o poder da Força escolhido."),
			B("forcenext", "FN", "Next power", "Próximo poder", "Selects the next Force power.", "Escolhe o próximo poder."),
			B("forceprev", "FP", "Previous power", "Poder anterior", "Selects the previous Force power.", "Escolhe o poder anterior."),
		]),
		("keys_force2", tr("KT_FORCE2", "Force 2", "Força 2"), [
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
		("keys_resolve", "RESOLVE", [
			B("+rs_block", "BLOCK", "Block (hold)", "Bloquear (segurar)",
			  "Hold to defend. A perfect block is pressing close to the impact: it fills the attacker's posture and opens a counter-attack.",
			  "Segure para defender. O perfeito é apertar perto do impacto: enche a postura de quem atacou e abre o contra-ataque."),
			B("+altattack", "ALT", "Alternate attack", "Ataque alternativo", "Staff style with a direction: kick. Other styles: throws the saber.",
			  "Estilo bastão com uma direção: chute. Outros estilos: arremessa o sabre."),
			B("weapon 1", "W1", "Lightsaber", "Sabre de luz", "Draws the saber; with it drawn, turns it on and off. In Resolve, pressing it while a swing winds up is a feint.",
			  "Saca o sabre; com ele na mão, liga e desliga. No Resolve, apertar durante a preparação do golpe é uma finta."),
			B("saberAttackCycle", "STYLE", "Saber style", "Estilo de luta", "Cycles through your saber styles.", "Troca o estilo de luta do sabre."),
			B("rs_menu", "RSMENU", "Resolve menu", "Menu do Resolve", "Opens the Resolve options, in the main menu and in game.",
			  "Abre as opções do Resolve, no menu principal e no jogo."),
		]),
	]


def settings_menu(name, ingame, start):
	m = Menu(name, not ingame, "Configurações" + (" (no jogo)" if ingame else ""))
	if ingame:
		esc = ["close " + name, "open ingame"]
		m.props.append("outOfBoundsClick")
	else:
		esc = ["close all", "open main"]
	m.onClose = ["uiScript saveControls"]
	m.onESC = ['play "sound/interface/esc.wav"'] + esc
	background(m, ingame)
	title(m, tr("SETTINGS", "Settings", "Configurações"),
		  tr("BACK_GAME", "Back", "Voltar") if ingame else tr("BACK_MAIN", "Main menu", "Menu principal"), esc)

	cats = [("video", tr("C_VIDEO", "Display", "Tela")), ("gfx", tr("C_GFX", "Graphics", "Gráficos")),
			("sound", tr("C_SOUND", "Sound", "Som")), ("mouse", tr("C_MOUSE", "Mouse", "Mouse")),
			("keys", tr("C_KEYS", "Keys", "Teclas")), ("game", tr("C_GAME", "Game", "Jogo")),
			("ui", tr("C_UI", "Interface", "Interface"))]
	groups = ["set_" + c for c, _ in cats]
	tabs = bind_rows()
	tab_groups = [g for g, _, _ in tabs]

	def show(cat, tab=None):
		cmds = ["hide " + g for g in groups + tab_groups + ["set_apply"]]
		cmds.append("show set_" + cat)
		if cat == "keys":
			cmds.append("show " + (tab or "keys_move"))
		if cat in ("video", "gfx"):
			cmds.append("show set_apply")
		return cmds

	y = 92
	for c, label in cats:
		m.add(name="cat_" + c, type=T_BUTTON, style=CAT, r=(58, y, 150, 24), text=label, rsGroupSel="set_" + c,
			  action=[SND] + show(c))
		y += 25
	m.add(name="cat_resolve", type=T_BUTTON, style=CAT, r=(58, y + 10, 150, 24), text=tr("NAV_RESOLVE", "Resolve", "Resolve"),
		  descText=tr("NAV_RESOLVE_D", "Combat rules, HUD, bots and the Resolve keys.", "Regras do combate, HUD, bots e as teclas do Resolve."),
		  action=[SND, "close " + name, "open resolve"])

	X, W, RH = 236, 372, 21

	def rows(group, y0, items, rh=RH):
		y = y0
		for it in items:
			it = dict(it)
			kind = it.pop("kind")
			base = dict(group=group, style=ROW, r=(X, y, W, rh - 1), visible=0)
			if kind == "sec":
				m.add(group=group, style=SECTION, r=(X, y + 2, W, 14), visible=0, decoration=True, text=it["text"])
				y += 20
				continue
			if kind == "yesno":
				base.update(type=T_YESNO)
			elif kind == "multi":
				base.update(type=T_MULTI)
			elif kind == "slider":
				base.update(type=T_SLIDER)
			elif kind == "bind":
				base.update(type=T_BIND)
			elif kind == "button":
				base.update(type=T_BUTTON)
			elif kind == "edit":
				base.update(type=T_EDIT)
			base.update(it)
			base.setdefault("action", [SND])
			m.add(**base)
			y += rh
		return y

	on_off = [(tr("ON", "On", "Ligado"), 1), (tr("OFF", "Off", "Desligado"), 0)]
	on_off = [(on_off[1][0], 0), (on_off[0][0], 1)]
	# --- tela
	modes = [(tr("MODE_DESKTOP", "Desktop resolution", "Resolução da área de trabalho"), -2), (tr("MODE_CUSTOM", "Custom (r_customwidth)", "Personalizada (r_customwidth)"), -1),
			 ("1280 x 720", 13), ("1280 x 1024", 8), ("1600 x 1200", 9), ("1024 x 768", 6)]
	rows("set_video", 92, [
		dict(kind="sec", text=tr("S_DISPLAY", "Display", "Tela")),
		dict(kind="multi", text=tr("O_MODE", "Resolution", "Resolução"), cvar="r_mode", cvarFloatList=modes,
			 descText=tr("O_MODE_D", "Desktop resolution is the sharpest. Needs Apply.", "A resolução da área de trabalho é a mais nítida. Precisa aplicar.")),
		dict(kind="multi", text=tr("O_FULL", "Full screen", "Tela cheia"), cvar="r_fullscreen", cvarFloatList=on_off,
			 descText=tr("O_FULL_D", "Off with no border gives a borderless window. Needs Apply.", "Desligada e sem borda vira janela sem borda. Precisa aplicar.")),
		dict(kind="multi", text=tr("O_BORDER", "Window border", "Borda da janela"), cvar="r_noborder",
			 cvarFloatList=[(tr("ON", "On", "Ligado"), 0), (tr("OFF", "Off", "Desligado"), 1)],
			 descText=tr("O_BORDER_D", "Only for windowed mode. Needs Apply.", "Só para o modo janela. Precisa aplicar.")),
		dict(kind="multi", text=tr("O_VSYNC", "Vertical sync", "Sincronia vertical"), cvar="r_swapInterval", cvarFloatList=on_off,
			 descText=tr("O_VSYNC_D", "Removes tearing; adds a little input delay.", "Tira o rasgo da imagem; adiciona um pouco de atraso.")),
		dict(kind="multi", text=tr("O_FPS", "Frame limit", "Limite de quadros"), cvar="com_maxfps",
			 cvarFloatList=[("60", 60), ("85", 85), ("100", 100), ("125", 125), ("144", 144), ("165", 165), ("240", 240), ("333", 333)],
			 descText=tr("O_FPS_D", "125 or 333 are the classic values for movement in JKA.", "125 ou 333 são os valores clássicos para o movimento no JKA.")),
		dict(kind="slider", text=tr("O_FOV", "Field of view", "Campo de visão"), cvarFloat=("cg_fov", 80, 80, 130),
			 descText=tr("O_FOV_D", "How wide you see. 80 is the game default.", "O quanto você enxerga dos lados. 80 é o padrão do jogo.")),
		dict(kind="slider", text=tr("O_GAMMA", "Brightness", "Brilho"), cvarFloat=("r_gamma", 1, 0.5, 3),
			 descText=tr("O_GAMMA_D", "Overall brightness of the game.", "Brilho geral do jogo.")),
	])
	# --- gráficos
	rows("set_gfx", 92, [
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
	])
	m.add(name="apply", group="set_apply", type=T_BUTTON, style=PRIMARY, r=(X, 312, 150, 22), visible=0,
		  text=tr("APPLY", "Apply", "Aplicar"),
		  descText=tr("APPLY_D", "Restarts the video to use the new display and graphics settings.", "Reinicia o vídeo para usar os novos ajustes de tela e gráficos."),
		  action=[SND, 'exec "vid_restart"'])
	# --- som
	rows("set_sound", 92, [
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
	])
	# --- mouse
	rows("set_mouse", 92, [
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
	])
	# --- teclas
	# abas com a largura do texto mais longo (inglês ou português), espaço igual entre elas
	widths = [label_w(label, "rajdhani-latin-600-normal.ttf", 7.6, 0.14, True) for g, label, binds in tabs]
	gap = (W - sum(widths)) / (len(tabs) - 1)
	tx = X
	for (g, label, binds), w in zip(tabs, widths):
		m.add(name="tab_" + g, type=T_BUTTON, group="set_keys", style=TAB, r=(round(tx, 1), 84, round(w + 2, 1), 16),
			  visible=0, text=label, rsGroupSel=g, action=[SND] + show("keys", g))
		tx += w + gap
	m.add(group="set_keys", style=LINE, r=(X, 101, W, 1), visible=0, forecolor="0.949 0.965 0.98 0.12", decoration=True)
	for g, label, binds in tabs:
		items = [dict(kind="bind", cvar=c, text=l, descText=d) for c, l, d in binds]
		yend = rows(g, 106, items, rh=20)
		if g == "keys_resolve":
			m.add(name="rs_defaultkeys", group=g, type=T_BUTTON, style=GHOST, r=(X, yend + 8, W, 24), visible=0, rsColor=AMBER,
				  text=tr("DEFAULT_KEYS", "Use recommended keys", "Usar teclas recomendadas"), rsSub=tr("DEFAULT_KEYS_S", "Mouse 2 \u00b7 Mouse 3 \u00b7 F7", "Mouse 2 \u00b7 Mouse 3 \u00b7 F7"),
				  descText=tr("DEFAULT_KEYS_D", "Block on the right mouse button, alternate attack on the wheel button, Resolve menu on F7.",
							  "Bloqueio no botão direito, ataque alternativo no botão da rodinha, menu do Resolve no F7."),
				  action=[SND, "uiScript rs_defaultKeys"])
	# --- jogo
	rows("set_game", 92, [
		dict(kind="sec", text=tr("S_GAME", "Game", "Jogo")),
		dict(kind="yesno", text=tr("O_RUN", "Always run", "Sempre correr"), cvar="cl_run",
			 descText=tr("O_RUN_D", "Runs by default; the walk key walks.", "Corre por padrão; a tecla de andar anda.")),
		dict(kind="multi", text=tr("O_AUTOSW", "Weapon auto switch", "Trocar arma ao pegar"), cvar="cg_autoswitch",
			 cvarFloatList=[(tr("V_NEVER", "Never", "Nunca"), 0), (tr("V_SAFE", "Best safe weapon", "Melhor arma segura"), 1), (tr("V_BEST", "Best weapon", "Melhor arma"), 2)],
			 descText=tr("O_AUTOSW_D", "What happens when you pick up a weapon.", "O que acontece ao pegar uma arma.")),
		dict(kind="yesno", text=tr("O_3RD", "Third person", "Terceira pessoa"), cvar="cg_thirdPerson",
			 descText=tr("O_3RD_D", "Camera behind the character. Best for saber combat.", "Câmera atrás do personagem. A melhor para o sabre.")),
		dict(kind="multi", text=tr("O_CROSS", "Crosshair", "Mira"), cvar="cg_drawCrosshair", cvarFloatList=on_off,
			 descText=tr("O_CROSS_D", "Shows the crosshair.", "Mostra a mira.")),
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
	])
	# --- interface
	rows("set_ui", 92, [
		dict(kind="sec", text=tr("S_UI", "Interface", "Interface")),
		dict(kind="multi", text=tr("O_LANG", "Language", "Idioma"), cvar="ui_rsLang", cvarStrList=[("English", "en"), (tr("LANG_PT", "Portugu\u00eas", "Portugu\u00eas"), "pt")],
			 descText=tr("O_LANG_D", "Language of the Resolve menus. Changes right away.", "Idioma dos menus do Resolve. Muda na hora.")),
		dict(kind="multi", text=tr("O_THEME", "Menu style", "Estilo dos menus"), cvar="ui_rsTheme",
			 cvarFloatList=[("Resolve", 1), (tr("V_CLASSIC", "Classic", "Clássico"), 0)],
			 descText=tr("O_THEME_D", "Classic brings back the original menus. Reloads the menus.", "Clássico volta aos menus originais. Recarrega os menus."),
			 action=[SND, "uiScript rs_reloadMenus"]),
		dict(kind="multi", text=tr("O_HUDSTYLE", "Resolve HUD", "HUD do Resolve"), cvar="rs_hudStyle",
			 cvarFloatList=[(tr("HUD_0", "JKA + center bar", "JKA + barra central"), 0), (tr("HUD_1", "Full", "Completa"), 1), (tr("HUD_2", "Full + center bar", "Completa + barra central"), 2)],
			 descText=tr("O_HUDSTYLE_D", "How the Resolve bars appear in game.", "Como as barras do Resolve aparecem no jogo.")),
		dict(kind="multi", text=tr("O_FPSSHOW", "Show FPS", "Mostrar FPS"), cvar="cg_drawFPS", cvarFloatList=on_off,
			 descText=tr("O_FPSSHOW_D", "Frames per second in the corner.", "Quadros por segundo no canto.")),
		dict(kind="multi", text=tr("O_TIMER", "Show timer", "Mostrar tempo"), cvar="cg_drawTimer", cvarFloatList=on_off,
			 descText=tr("O_TIMER_D", "Match time in the corner.", "Tempo da partida no canto.")),
		dict(kind="slider", text=tr("O_BGCYCLE", "Background change", "Troca do fundo"), cvarFloat=("ui_rsBgCycle", 24, 8, 60), rsUnit="s",
			 descText=tr("O_BGCYCLE_D", "Seconds between map pictures in the main menu.", "Segundos entre as fotos de mapa no menu principal.")),
	])
	m.add(name="detail", style=DETAIL, r=(630, 92, 184, 240), rsAnchor=RIGHT, decoration=True)
	hints(m, tr("HINTS_SETTINGS", "UP DOWN:choose|Enter:change|Backspace:clear key|Esc:back",
				"UP DOWN:escolher|Enter:mudar|Backspace:apagar tecla|Esc:voltar"))
	m.onOpen = ["uiScript loadControls"] + show(start, "keys_resolve" if start == "keys" and name.endswith("_rs") else None)
	return m


# ------------------------------------------------------------------ menu do Resolve
def resolve_menu():
	m = Menu("resolve", True, "Menu do Resolve (F7 ou /rs_menu)")
	esc = ["uiScript rs_close"]
	m.onClose = ["uiScript saveControls"]
	m.onESC = ['play "sound/interface/esc.wav"'] + esc
	background(m, False)
	title(m, "Resolve", tr("BACK", "Back", "Voltar"), esc,
		  tr("RS_SUB", "saber combat options", "opções do combate de sabre"))
	cats = [("rules", tr("RC_RULES", "Rules", "Regras")), ("hud", tr("RC_HUD", "HUD", "HUD")),
			("keys", tr("C_KEYS", "Keys", "Teclas")), ("screen", tr("C_VIDEO", "Display", "Tela"))]
	groups = ["rs_" + c for c, _ in cats]

	def show(cat):
		return ["hide " + g for g in groups] + ["show rs_" + cat]

	y = 92
	for c, label in cats:
		m.add(name="cat_" + c, type=T_BUTTON, style=CAT, r=(58, y, 150, 24), text=label, rsGroupSel="rs_" + c, action=[SND] + show(c))
		y += 25
	X, W = 236, 372
	# regras: cartões de preset
	m.add(group="rs_rules", style=SECTION, r=(X, 94, W, 14), visible=0, decoration=True,
		  text=tr("RS_PRESETS", "Rule presets", "Presets de regras"))
	cards = [("treino", tr("PRESET_TRAIN", "Training", "Treino"), tr("PRESET_TRAIN_S", "perfect in 250 ms", "perfeito em 250 ms"), 1,
			  tr("PRESET_TRAIN_D", "Bigger perfect window, posture recovers faster, Apprentice bots and the timing display on.",
				 "Janela do perfeito maior, postura recupera mais rápido, bots Aprendiz e o modo treino ligado.")),
			 ("padrao", tr("PRESET_STD", "Standard", "Padrão"), tr("PRESET_STD_S", "perfect in 150 ms", "perfeito em 150 ms"), 2,
			  tr("PRESET_STD_D", "The rules as designed.", "As regras como foram pensadas.")),
			 ("hardcore", tr("PRESET_HARD", "Hardcore", "Hardcore"), tr("PRESET_HARD_S", "perfect in 100 ms", "perfeito em 100 ms"), 3,
			  tr("PRESET_HARD_D", "Smaller perfect window, slow posture recovery, stronger decisive blow and Master bots.",
				 "Janela do perfeito menor, postura recupera devagar, golpe decisivo mais forte e bots Mestre."))]
	cx = X
	for key, label, sub, val, desc in cards:
		m.add(name="card_" + key, group="rs_rules", type=T_BUTTON, style=CARD, r=(cx, 114, 120, 44), visible=0, text=label,
			  rsSub=sub, rsSel=("ui_rsPreset", str(val)), descText=desc, action=[SND, 'exec "exec resolve_%s.cfg"' % key])
		cx += 126
	m.add(group="rs_rules", style=SECTION, r=(X, 172, W, 14), visible=0, decoration=True,
		  text=tr("RS_BOTS", "Bot difficulty", "Dificuldade dos bots"))
	segs = [(tr("BOTS_ADDBOT", "/addbot level", "nível do /addbot"), 0), (tr("BOTS_1", "Apprentice", "Aprendiz"), 1),
			(tr("BOTS_2", "Knight", "Cavaleiro"), 2), (tr("BOTS_3", "Master", "Mestre"), 3)]
	sx = X
	for lab, v in segs:
		w = (W - 3 * 6) / 4
		m.add(name="bots_%d" % v, group="rs_rules", type=T_BUTTON, style=SEGMENT, r=(sx, 192, w, 20), visible=0, text=lab,
			  rsSel=("rs_botSkill", str(v)),
			  descText=tr("BOTS_D", "How well bots time their blocks. The /addbot level picks it per bot.",
						  "O quanto os bots acertam o tempo do bloqueio. O nível do /addbot escolhe por bot."),
			  action=[SND, "setcvar rs_botSkill %d" % v])
		sx += w + 6
	m.add(group="rs_rules", style=SECTION, r=(X, 226, W, 14), visible=0, decoration=True,
		  text=tr("RS_NOW", "Current values", "Valores atuais"))
	kv = [(tr("ST_PERFECT", "Perfect block", "Bloqueio perfeito"), "rs_pbWindow", "ms"),
		  (tr("SI_NORMAL", "Normal block up to", "Bloqueio normal até"), "rs_blockNormalMax", "ms"),
		  (tr("SI_DECAY", "Posture recovery", "Recuperação da postura"), "rs_postureDecay", "/ s"),
		  (tr("KV_DECISIVE", "Decisive blow", "Golpe decisivo"), "rs_breakDamageBonus", "%")]
	y = 244
	for i, (lab, cv, unit) in enumerate(kv):
		m.add(name="kv_%d" % i, group="rs_rules", style=KV, r=(X, y, W, 20), visible=0, text=lab, cvar=cv, rsUnit=unit, decoration=True)
		y += 21
	m.add(group="rs_rules", style=TEXT, r=(X, y + 8, W, 24), visible=0, decoration=True, font=F_TEXT, textscale=0.68,
		  forecolor="0.949 0.965 0.98 0.5", autowrapped=True,
		  text=tr("RS_RULES_NOTE", "Rules apply to the whole server. In your own game they change right away; type /rs_info in the console for every value.",
				  "As regras valem para o servidor inteiro. No seu jogo, mudam na hora; digite /rs_info no console para ver todos os valores."))
	on_off = [(tr("OFF", "Off", "Desligado"), 0), (tr("ON", "On", "Ligado"), 1)]
	# HUD
	yy = 92
	m.add(group="rs_hud", style=SECTION, r=(X, yy + 2, W, 14), visible=0, decoration=True, text=tr("RC_HUD", "HUD", "HUD"))
	yy += 20
	hud_rows = [
		(T_MULTI, tr("O_HUDSTYLE", "Resolve HUD", "HUD do Resolve"), dict(cvar="rs_hudStyle",
			cvarFloatList=[(tr("HUD_0", "JKA + center bar", "JKA + barra central"), 0), (tr("HUD_1", "Full", "Completa"), 1), (tr("HUD_2", "Full + center bar", "Completa + barra central"), 2)]),
		 tr("O_HUDSTYLE_D", "How the Resolve bars appear in game.", "Como as barras do Resolve aparecem no jogo.")),
		(T_MULTI, tr("H_RING", "Guard ring", "Anel de guarda"), dict(cvar="rs_hudRing", cvarFloatList=on_off),
		 tr("H_RING_D", "Ring around the crosshair while you guard; fills up to the perfect window.", "Anel em volta da mira enquanto você guarda; enche até a janela do perfeito.")),
		(T_MULTI, tr("H_POSTURE", "Posture bar", "Barra de postura"), dict(cvar="rs_hudPosture", cvarFloatList=on_off),
		 tr("H_POSTURE_D", "Your posture bar.", "A sua barra de postura.")),
		(T_MULTI, tr("H_ENEMY", "Others' posture", "Postura dos outros"), dict(cvar="rs_hudEnemy", cvarFloatList=on_off),
		 tr("H_ENEMY_D", "Small posture bar above opponents.", "Barra pequena de postura sobre os adversários.")),
		(T_MULTI, tr("H_TEXT", "Labels", "Etiquetas"), dict(cvar="rs_hudText", cvarFloatList=on_off),
		 tr("H_TEXT_D", "PERFECT, BLOCK +15, POOR +40 under the crosshair.", "PERFEITO, BLOQUEIO +15, RUIM +40 abaixo da mira.")),
		(T_MULTI, tr("H_FLASH", "Edge flash", "Flash na borda"), dict(cvar="rs_hudFlash", cvarFloatList=on_off),
		 tr("H_FLASH_D", "Screen edge flashes on a perfect block and on a posture break.", "A borda da tela pisca no perfeito e na postura quebrada.")),
		(T_MULTI, tr("H_TIMING", "Training display", "Modo treino"), dict(cvar="rs_hudTiming", cvarFloatList=on_off),
		 tr("H_TIMING_D", "Shows the block timing and the last 10 blocks.", "Mostra o tempo de cada bloqueio e os últimos 10.")),
		(T_MULTI, tr("H_CB", "Colorblind mode", "Modo daltônico"), dict(cvar="rs_hudColorblind", cvarFloatList=on_off),
		 tr("H_CB_D", "Patterns instead of colors.", "Padrões no lugar das cores.")),
		(T_SLIDER, tr("H_SCALE", "Size", "Tamanho"), dict(cvarFloat=("rs_hudScale", 1, 0.5, 2)),
		 tr("H_SCALE_D", "Size of every Resolve HUD element.", "Tamanho de todos os elementos da HUD do Resolve.")),
	]
	for i, (t, lab, extra, desc) in enumerate(hud_rows):
		m.add(name="hud_%d" % i, group="rs_hud", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc,
			  action=[SND], **extra)
		yy += 21
	# teclas
	m.add(group="rs_keys", style=SECTION, r=(X, 94, W, 14), visible=0, decoration=True, text=tr("C_KEYS", "Keys", "Teclas"))
	yy = 112
	for c, l, d in bind_rows()[-1][2]:
		m.add(group="rs_keys", type=T_BIND, style=ROW, r=(X, yy, W, 20), visible=0, cvar=c, text=l, descText=d, action=[SND])
		yy += 21
	m.add(name="rs_defaultkeys", group="rs_keys", type=T_BUTTON, style=GHOST, r=(X, yy + 8, W, 24), visible=0, rsColor=AMBER,
		  text=tr("DEFAULT_KEYS", "Use recommended keys", "Usar teclas recomendadas"), rsSub=tr("DEFAULT_KEYS_S", "Mouse 2 \u00b7 Mouse 3 \u00b7 F7", "Mouse 2 \u00b7 Mouse 3 \u00b7 F7"),
		  descText=tr("DEFAULT_KEYS_D", "Block on the right mouse button, alternate attack on the wheel button, Resolve menu on F7.",
					  "Bloqueio no botão direito, ataque alternativo no botão da rodinha, menu do Resolve no F7."),
		  action=[SND, "uiScript rs_defaultKeys"])
	# tela
	m.add(group="rs_screen", style=SECTION, r=(X, 94, W, 14), visible=0, decoration=True, text=tr("C_VIDEO", "Display", "Tela"))
	scr = [("desk", tr("T_DESK", "Desktop resolution, full screen", "Resolução da área de trabalho, tela cheia"), "rs_tela",
			tr("T_DESK_D", "Uses your monitor's resolution, the sharpest option. Restarts the video.", "Usa a resolução do monitor, a opção mais nítida. Reinicia o vídeo.")),
		   ("win", tr("T_WIN", "Borderless window", "Janela sem borda"), "rs_tela janela",
			tr("T_WIN_D", "Window the size of the screen, with no border. Restarts the video.", "Janela do tamanho da tela, sem borda. Reinicia o vídeo.")),
		   ("sharp", tr("T_SHARP", "Sharpest image", "Imagem mais nítida"), "rs_tela nitida",
			tr("T_SHARP_D", "Full textures, trilinear and anisotropic filter, 4x antialiasing. Restarts the video.", "Texturas no máximo, filtro trilinear e anisotrópico, antisserrilhado 4x. Reinicia o vídeo.")),
		   ("info", tr("T_INFO", "Show screen info", "Ver informações da tela"), "rs_tela info",
			tr("T_INFO_D", "Prints the real size the game draws at in the console.", "Mostra no console o tamanho real em que o jogo desenha."))]
	yy = 112
	for key, lab, cmd, desc in scr:
		m.add(name="scr_" + key, group="rs_screen", type=T_BUTTON, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc,
			  action=[SND, 'exec "%s"' % cmd])
		yy += 21
	m.add(name="detail", style=DETAIL, r=(630, 92, 184, 240), rsAnchor=RIGHT, decoration=True)
	hints(m, tr("HINTS_RESOLVE", "UP DOWN:choose|Enter:change|Esc:back", "UP DOWN:escolher|Enter:mudar|Esc:voltar"))
	m.onOpen = ["uiScript loadControls"] + show("rules")
	return m


# ------------------------------------------------------------------ diálogos
def dialog(name, title_t, body_t, buttons, esc, live, comment):
	m = Menu(name, not live, comment)
	if live:
		m.props.append("outOfBoundsClick")
	m.onESC = ['play "sound/interface/esc.wav"'] + esc
	background(m, live)
	m.add(name="panel", style=PANEL, r=(267, 170, 320, 140), rsAnchor=CENTER, decoration=True)
	m.add(name="dtitle", style=TEXT, r=(287, 186, 280, 24), rsAnchor=CENTER, text=title_t, font=F_DISPB, textscale=1.6,
		  forecolor="0.949 0.965 0.98 1", decoration=True)
	m.add(name="dbody", style=TEXT, r=(287, 214, 280, 40), rsAnchor=CENTER, text=body_t, font=F_TEXT, textscale=0.75,
		  forecolor="0.949 0.965 0.98 0.7", decoration=True, autowrapped=True)
	bx = 287 + 280
	for i, (lab, style, cmds, color) in enumerate(reversed(buttons)):
		w = 100
		bx -= w
		kw = dict(name="btn_%d" % i, type=T_BUTTON, style=style, r=(bx, 272, w, 22), rsAnchor=CENTER, text=lab, action=[SND] + cmds)
		if color:
			kw["rsColor"] = color
		m.add(**kw)
		bx -= 8
	return m


# ------------------------------------------------------------------ servidores (etapa 2)
def servers_menu():
	m = Menu("joinserver", True, "Servidores: lista, filtros e o cartao do servidor escolhido")
	m.props = ["outOfBoundsClick"]
	m.onOpen = ["uiScript UpdateFilter"]
	esc = ['play "sound/interface/esc.wav"', "uiScript closeJoin", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, tr("SB_TITLE", "Servers", "Servidores"), "@RS_BACK", esc[1:])

	# filtros: fonte, jogo (mod), modo; vazios e cheios
	fl = [
		dict(name="netsource", ownerdraw=220, text=tr("SB_SOURCE", "Source", "Fonte"),
			 descText=tr("SB_SOURCE_D", "Internet, your local network or your favorites.", "Internet, sua rede local ou seus favoritos.")),
		dict(name="netfilter", ownerdraw=222, text=tr("SB_FILTER", "Game", "Jogo"),
			 descText=tr("SB_FILTER_D", "Show only servers running this game or mod.", "Mostra só servidores com este jogo ou mod.")),
		dict(name="gametypefilter", ownerdraw=253, text=tr("SB_MODE", "Mode", "Modo"),
			 descText=tr("SB_MODE_D", "Show only one game mode.", "Mostra só um modo de jogo.")),
	]
	x = 40
	for f in fl:
		m.add(type=T_OWNERDRAW, style=ROW, r=(x, 62, 182, 22), action=[SND], **f)
		x += 186
	m.add(name="viewEmpty", type=T_YESNO, style=ROW, r=(40, 86, 182, 22), cvar="ui_browserShowEmpty",
		  text=tr("SB_EMPTY", "Show empty", "Mostrar vazios"), action=[SND, "uiScript RefreshFilter"])
	m.add(name="viewFull", type=T_YESNO, style=ROW, r=(226, 86, 182, 22), cvar="ui_browserShowFull",
		  text=tr("SB_FULL", "Show full", "Mostrar cheios"), action=[SND, "uiScript RefreshFilter"])
	m.add(name="refresh", type=T_BUTTON, style=GHOST, r=(412, 86, 87, 22), text=tr("SB_REFRESH", "Refresh", "Atualizar"),
		  action=[SND, "uiScript RefreshFilter"])
	m.add(name="newlist", type=T_BUTTON, style=GHOST, r=(503, 86, 97, 22), text=tr("SB_NEWLIST", "New list", "Nova lista"),
		  action=[SND, "uiScript RefreshServers"])

	# cabeçalhos que ordenam e a lista (5 colunas: posição, largura, caracteres)
	cols = [(2, 40, 258), (248, 40, 104), (352, 5, 64), (424, 20, 100), (488, 20, 47)]
	heads = [tr("SB_C_SERVER", "Server", "Servidor"), tr("SB_C_MAP", "Map", "Mapa"), tr("SB_C_PLAYERS", "Players", "Jogadores"),
			 tr("SB_C_MODE", "Mode", "Modo"), tr("SB_C_PING", "Ping", "Ping")]
	for i, (c, h) in enumerate(zip(cols, heads)):
		nxt = cols[i + 1][0] if i + 1 < len(cols) else 536
		m.add(name="col_%d" % i, type=T_BUTTON, style=COLHEAD, r=(40 + 4 + c[0] - 6, 116, nxt - c[0], 18), text=h,
			  rsSel=("", str(i)), action=[SND, "uiScript ServerSort %d" % i])
	m.add(name="serverlist", type=T_LISTBOX, style=LIST, r=(40, 136, 560, 250), rsAnchor=STRETCH, feeder=2, elementwidth=120,
		  elementheight=20, elementtype=0, columns="5 " + "  ".join("%d %d %d" % c for c in cols),
		  rsSub=tr("SB_EMPTYLIST", "No servers here yet. Press Refresh or get a new list.", "Nenhum servidor ainda. Atualize ou pegue uma lista nova."),
		  doubleClick=["uiScript checkpassword"])
	m.add(name="status", style=STATUS, r=(40, 392, 420, 16), decoration=True)

	# ações embaixo
	acts = [
		("passwordText", tr("SB_PASSWORD", "Password", "Senha"), ["open password_popmenu"], None),
		("createFavoriteText", tr("SB_NEWFAV", "New favorite", "Novo favorito"), ["open createfavorite_popmenu"], None),
		("addFavorite", tr("SB_ADDFAV", "Add favorite", "Favoritar"), ["uiScript addFavorite"], 0x1000),
		("delfavorite", tr("SB_DELFAV", "Remove favorite", "Desfavoritar"), ["uiScript DeleteFavorite", "uiScript UpdateFilter"], 0x4),
		("serverinfoText", tr("SB_INFO", "Server info", "Info do servidor"), ["open serverinfo_popmenu"], None),
		("findplayerText", tr("SB_FIND", "Find player", "Achar jogador"), ["open findplayer_popmenu"], None),
	]
	x = 40
	for i, (nm, label, act, flag) in enumerate(acts):
		w = 92
		kw = dict(name=nm, type=T_BUTTON, style=GHOST, r=(x, 414, w, 22), text=label, action=[SND] + act)
		if flag:
			kw["ownerdrawFlag"] = flag
		m.add(**kw)
		if nm != "addFavorite":	# favoritar e desfavoritar ocupam o mesmo lugar
			x += w + 4
	# cartão do servidor e o botão de entrar
	m.add(name="card", style=BROWSERINFO, r=(614, 62, 200, 324), rsAnchor=RIGHT,
		  rsSub=tr("SB_PICK", "Pick a server to see the map, the players and its rules.", "Escolha um servidor para ver o mapa, os jogadores e as regras."),
		  decoration=True)
	m.add(name="join_button", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT,
		  text=tr("SB_JOIN", "Join", "Entrar"), action=[SND, "uiScript checkpassword"])
	hints(m, tr("HINTS_SERVERS", "UP DOWN:choose|Enter:join|Esc:back", "UP DOWN:escolher|Enter:entrar|Esc:voltar"))
	return m


tr("SB_SRC_LAN", "Local network", "Rede local")
tr("SB_SRC_NET", "Internet", "Internet")
tr("SB_SRC_FAV", "Favorites", "Favoritos")
tr("SB_ALL", "All", "Todos")
tr("SB_PLAYERS", "Players", "Jogadores")
tr("SB_PING", "Ping", "Ping")
tr("SB_FORCELIM", "Force restricted", "Força limitada")
tr("SB_REFRESHING", "Getting server info: %i servers", "Consultando servidores: %i")
tr("SB_COUNT", "%i of %i servers", "%i de %i servidores")


def quit_menu():
	return dialog("quitMenu", tr("Q_TITLE", "Quit Jedi Academy?", "Sair do Jedi Academy?"),
				  tr("Q_BODY", "Your settings are already saved.", "Os seus ajustes já estão salvos."),
				  [(tr("NO", "No", "Não"), GHOST, ["close quitMenu", "open main"], None),
				   (tr("NAV_QUIT", "Quit", "Sair"), PRIMARY, ['play "sound/weapons/saber/saberoff"', "uiScript Quit"], RED)],
				  ["close quitMenu", "open main"], False, "Sair do jogo")


def leave_menu():
	return dialog("ingame_leave", tr("L_TITLE", "Leave the game?", "Sair da partida?"),
				  tr("L_BODY", "Go back to the main menu or close Jedi Academy.", "Volte ao menu principal ou feche o Jedi Academy."),
				  [(tr("L_MAIN", "Main menu", "Menu principal"), GHOST, ["uiScript leave"], None),
				   (tr("NAV_QUIT", "Quit", "Sair"), PRIMARY, ["uiScript Quit"], RED)],
				  ["close ingame_leave", "open ingame"], True, "Sair da partida")


# ------------------------------------------------------------------ listas e textos
MAIN_CLASSIC = ["player", "player2", "createserver", "connect", "rules", "rules_games", "rules_force",
				"rules_weapons", "rules_items", "rules_moves", "demo", "password", "error", "serverinfo", "findplayer",
				"createfavorite", "multiplayer", "advancedcreateserver", "saber", "quickgame", "quickgame2", "quickbots",
				"vid_warning", "videodriver", "password_request"]
INGAME_CLASSIC = ["connect", "ingame_about", "ingame_addbot", "ingame_callvote", "ingame_join", "ingame_player",
				  "ingame_player2", "ingame_playerforce", "ingame_saber", "ingame_siegeobjectives", "ingame_vote",
				  "ingame_orders", "ingame_voicechat", "siege_msg", "siege_class", "vid_warning", "ingame_objectives"]


def write_lists():
	def lst(fname, ours, classic, comment):
		o = ["// RESOLVE: gerado por resolve-assets/gen_ui.py. " + comment, "{"]
		for f in ours:
			o.append('\tloadMenu { "ui/rs/%s.menu" }' % f)
		for f in classic:
			o.append('\tloadMenu { "ui/jamp/%s.menu" }\t// original do jogo, com o tema' % f)
		o.append("}")
		with open(os.path.join(OUT, fname), "wb") as fh:
			fh.write(("\n".join(o) + "\n").replace("\n", "\r\n").encode("ascii"))
	lst("menus.txt", ["main", "servers", "settings", "resolve", "quit"], MAIN_CLASSIC, "Menus do menu principal (ui_rsTheme 1).")
	lst("ingame.txt", ["ingame", "ingame_settings", "resolve", "leave"], INGAME_CLASSIC, "Menus dentro do jogo (ui_rsTheme 1).")


def write_strings():
	o = ["# RESOLVE: gerado por resolve-assets/gen_ui.py. CHAVE<tab>inglês<tab>português (Latin-1)."]
	for k in sorted(S):
		en, pt = S[k]
		for t in (en, pt):
			if "\t" in t or "\n" in t:
				raise SystemExit("tabulação ou quebra em " + k)
		o.append("%s\t%s\t%s" % (k, en, pt))
	data = ("\n".join(o) + "\n").replace("\n", "\r\n").encode("latin-1")
	with open(os.path.join(OUT, "strings.txt"), "wb") as f:
		f.write(data)


def main():
	write_menu("main.menu", [main_menu()], assets=True)
	write_menu("settings.menu", [settings_menu("setup_menu", False, "video"), settings_menu("controlsMenu", False, "keys")])
	write_menu("ingame.menu", [ingame_menu()], assets=True)
	write_menu("ingame_settings.menu", [settings_menu("ingame_setup", True, "video"), settings_menu("ingame_controls", True, "keys")])
	write_menu("resolve.menu", [resolve_menu()])
	write_menu("servers.menu", [servers_menu()])
	write_menu("quit.menu", [quit_menu()])
	write_menu("leave.menu", [leave_menu()])
	write_lists()
	write_strings()
	print("menus e %d textos gerados em %s" % (len(S), OUT))


if __name__ == "__main__":
	main()
