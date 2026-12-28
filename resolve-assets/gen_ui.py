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
LIST, COLHEAD, BROWSERINFO, STATUS, IMAGELIST, SWATCH, MAPCARD, CHOICE = range(26, 34)
STYLE_NAMES = {1: "NAV", 2: "TAB", 3: "ROW", 4: "PRIMARY", 5: "GHOST", 6: "SECTION", 7: "TEXT", 8: "PANEL", 9: "LINE",
			   10: "DIAMOND", 11: "EMBLEM", 12: "BG", 13: "HINTS", 14: "CAT", 16: "CARD", 17: "SEGMENT", 18: "DETAIL",
			   19: "CAPTION", 20: "SCRIM", 21: "KV", 22: "WORDMARK", 23: "PLAYERCARD", 24: "SERVERINFO", 25: "TITLE",
			   26: "LIST", 27: "COLHEAD", 28: "BROWSERINFO", 29: "STATUS", 30: "IMAGELIST", 31: "SWATCH", 32: "MAPCARD",
			   33: "CHOICE"}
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
tr("TAGLINE", "Timed saber combat", "Combate de sabre por tempo")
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
	m.add(name="player", type=T_BUTTON, style=PLAYERCARD, r=(46, 414, 150, 34),
		  descText=tr("NAV_CARD_D", "Your profile: kills, duels, perfect blocks and streaks.", "O seu perfil: kills, duelos, perfeitos e sequências."),
		  action=[SND, "close all", "open playerProfile"])
	for i, (x, w_, l, v) in enumerate([(206, 56, "@RS_PF_KILLS", "ui_rsPfMainKills"), (264, 86, "@RS_PF_DUELS", "ui_rsPfMainDuels")]):	# 1.3.1
		m.add(name="pfl%d" % i, style=TEXT, r=(x, 419, w_, 10), text=l, font=F_TEXT, textscale=0.62, forecolor="0.949 0.965 0.98 0.5", decoration=True)
		m.add(name="pfm%d" % i, style=TEXT, r=(x, 430, w_, 14), cvar=v, font=F_DISPB, textscale=1.25, forecolor="0.247 0.878 1 1", decoration=True)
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
			(tr("BOTS_2", "Knight", "Cavaleiro"), 2), (tr("BOTS_3", "Master", "Mestre"), 3),
			(tr("BOTS_4", "Grand Master", "Grão-Mestre"), 4)]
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
	m.add(name="new_sec", style=SECTION, r=(x, 246, w, 14), rsAnchor=RIGHT, text=tr("MAIN_NEW", "How it works", "Como funciona"), decoration=True)
	news = [tr("NEWS_1", "Hold block just before the hit: the shorter the guard, the better the block.",
			   "Segure o bloqueio logo antes do golpe: quanto mais curta a guarda, melhor a defesa."),
			tr("NEWS_2", "Defending fills your Posture. Full Posture breaks your guard.",
			   "Defender enche a sua Postura. Postura cheia quebra a guarda."),
			tr("NEWS_3", "Bots and NPCs block with timing, by difficulty. F7 opens the Resolve menu.",
			   "Bots e NPCs bloqueiam no tempo, conforme o nível. F7 abre o menu do Resolve.")]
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
			 action=[SND, "close ingame", "open ingame_player"], cvarTest="g_gametype", showCvar=nonsiege, slot=2),
		dict(name="objectives", text=tr("IG_OBJ", "Objectives", "Objetivos"),
			 descText=tr("IG_OBJ_D", "Siege objectives for your team.", "Objetivos do Siege da sua equipe."),
			 action=[SND, "open ingame_objectives"], cvarTest="g_gametype", showCvar=["7"], slot=2),
		dict(name="controls", text=tr("IG_KEYS", "Keys", "Teclas"),
			 descText=tr("IG_KEYS_D", "Change any key, including the Resolve keys.", "Troque qualquer tecla, inclusive as do Resolve."),
			 action=[SND, "close ingame", "open ingame_controls"]),
		dict(name="setup", text=tr("IG_SETTINGS", "Settings", "Configurações"),
			 descText=tr("NAV_SETTINGS_D", "Display, graphics, sound, mouse, keys and interface.", "Tela, gráficos, som, mouse, teclas e interface."),
			 action=[SND, "close ingame", "open ingame_setup"]),
		dict(name="resolve", text=tr("NAV_RESOLVE", "Resolve", "Resolve"),
			 descText=tr("NAV_RESOLVE_D", "Combat rules, HUD, bots and the Resolve keys.", "Regras do combate, HUD, bots e as teclas do Resolve."),
			 action=[SND, "close ingame", "open resolve"]),
		dict(name="camera", text=tr("IG_CAMERA", "Camera", "Câmera"),
			 descText=tr("IG_CAMERA_D", "Distance, height, shoulder and field of view, with the game in view. Photo mode for pictures and videos.",
						 "Distância, altura, ombro e campo de visão, vendo o jogo. Photo mode para fotos e vídeos."),
			 action=[SND, "close ingame", "open ingame_camera"]),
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


# ------------------------------------------------------------------ câmera (1.0.4)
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
		("cg_thirdPersonCameraDamp", tr("CAM_DAMP", "Camera smoothing", "Suavidade da câmera"), 0, 1, 0.3,
		 tr("CAM_DAMP_D", "Lower = the camera follows you more softly. 100% = no smoothing.", "Menor = a câmera segue você mais macia. 100% = sem suavizar.")),
		("cg_thirdPersonTargetDamp", tr("CAM_TDAMP", "Aim smoothing", "Suavidade da mira"), 0, 1, 0.5,
		 tr("CAM_TDAMP_D", "Lower = the point the camera looks at moves more softly.", "Menor = o ponto para onde a câmera olha anda mais macio.")),
	]


def camera_block(m, X, y, W, group=None, anchor=None):
	"""presets e linhas da câmera; devolve o y depois da última linha"""
	g = dict(group=group, visible=0) if group else {}
	a = dict(rsAnchor=anchor) if anchor is not None else {}
	m.add(style=SECTION, r=(X, y, W, 14), decoration=True, text=tr("CAM_PRESETS", "Presets", "Presets"), **g, **a)
	y += 18
	sw = (W - 3 * 6) / 4
	sx = X
	for key, lab, val, desc in CAM_PRESETS:
		m.add(name="campre_" + key, type=T_BUTTON, style=SEGMENT, r=(sx, y, sw, 20), text=lab, rsSel=("ui_rsCamPreset", str(val)),
			  descText=desc, action=[SND, 'exec "exec resolve_cam_%s.cfg"' % key], **g, **a)
		sx += sw + 6
	y += 30
	m.add(style=SECTION, r=(X, y, W, 14), decoration=True, text=tr("CAM_ADJUST", "Adjust", "Ajustes"), **g, **a)
	y += 18
	on_off = [(tr("OFF", "Off", "Desligado"), 0), (tr("ON", "On", "Ligado"), 1)]
	m.add(name="cam_third", type=T_MULTI, style=ROW, r=(X, y, W, 20), text=tr("CAM_THIRD", "Third person", "Terceira pessoa"),
		  cvar="cg_thirdPerson", cvarFloatList=on_off,
		  descText=tr("CAM_THIRD_D", "Camera behind the character also with guns and Force (the saber is always in third person).",
					  "Câmera atrás do personagem também com armas e Força (com o sabre ela é sempre em terceira pessoa)."),
		  action=[SND], **g, **a)
	y += 21
	rw = W - 62
	for i, (cv, lab, lo, hi, dv, desc) in enumerate(cam_rows()):
		m.add(name="cam_%d" % i, type=T_SLIDER, style=ROW, r=(X, y, rw, 20), text=lab, cvarFloat=(cv, dv, lo, hi), descText=desc,
			  action=[SND, "setcvar ui_rsCamPreset 0"], **g, **a)
		m.add(name="camr_%d" % i, type=T_BUTTON, style=GHOST, r=(X + rw + 6, y + 1, 56, 18), text=tr("CAM_RESET", "Reset", "Restaurar"),
			  descText=desc, action=[SND, "setcvar %s %g" % (cv, dv), "setcvar ui_rsCamPreset 0"], **g, **a)
		y += 21
	return y


def camera_menu():
	"""painel de câmera dentro do jogo: fica à esquerda e deixa o jogo à vista para ver o ajuste na hora"""
	m = Menu("ingame_camera", False, "Câmera (dentro do jogo): painel lateral, o jogo continua visível")
	m.props.append("outOfBoundsClick")
	m.onESC = ['play "sound/interface/esc.wav"', "close ingame_camera", "open ingame"]
	X, W = 30, 350
	bg = m.add(name="cam_bg", style=PANEL, r=(X - 14, 52, W + 28, 400), rsAnchor=LEFT, decoration=True)
	m.add(name="cam_title", style=TEXT, r=(X, 62, W, 22), rsAnchor=LEFT, text=tr("IG_CAMERA", "Camera", "Câmera"),
		  font=F_DISPB, textscale=1.4, forecolor="0.949 0.965 0.98 1", decoration=True)
	y = camera_block(m, X, 94, W, anchor=LEFT)
	y += 8
	m.add(name="cam_photo", type=T_BUTTON, style=PRIMARY, r=(X, y, W, 24), rsAnchor=LEFT,
		  text=tr("CAM_PHOTO", "Photo mode", "Photo mode"), rsSub=tr("CAM_PHOTO_S", "F8", "F8"),
		  descText=tr("CAM_PHOTO_D", "Free camera, filters, lights, clean photos and videos. In demos and against bots you pause, step and slow down time.",
					  "Câmera livre, filtros, luzes, fotos limpas e vídeos. Em demos e contra bots você pausa, avança e desacelera o tempo."),
		  action=[SND, "close ingame_camera", "uiScript closeingame", 'exec "rs_photo"'])
	y += 30
	m.add(name="caption", style=CAPTION, r=(X, y, W, 36), rsAnchor=LEFT, decoration=True)
	bg["r"] = (X - 14, 52, W + 28, y + 44 - 52)	# o painel termina logo depois da legenda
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
			B("+rs_block", "BLOCK", "Block / aim (hold)", "Bloquear / mirar",
			  "Saber: hold to defend; pressing close to the impact is a perfect block. Firearm: hold to aim; only then attack shoots.",
			  "Sabre: segure para defender; apertar perto do impacto é o bloqueio perfeito. Arma de fogo: segure para mirar; só assim o ataque atira."),
			B("+altattack", "ALT", "Alternate attack", "Ataque alternativo", "Saber: throws it, staff included (Saber & Blaster Pistol: hold to aim). Firearm aimed: special shot. Bare hands or gun lowered: kick.",
			  "Sabre: arremessa, até o bastão (Saber & Blaster Pistol: segure para mirar). Arma na mira: tiro especial. Mãos livres ou arma baixa: chute."),
			B("weapon 1", "W1", "Lightsaber", "Sabre de luz", "Draws the saber; with it drawn, turns it on and off. Held: puts it away, hands free. While a swing winds up: feint.",
			  "Saca o sabre; com ele na mão, liga e desliga. Segurar: guarda, mãos livres. Na preparação do golpe: finta."),
			B("saberAttackCycle", "STYLE", "Saber style", "Estilo de luta", "Cycles through your saber styles.", "Troca o estilo de luta do sabre."),
			B("+rs_kick", "KICK", "Kick (suggested: X)", "Chute (sugestão: X)",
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
	# as resoluções são as mesmas de rsResList (ui_resolve.c); r_mode só tem tamanhos antigos
	modes = [(tr("MODE_DESKTOP", "Desktop resolution", "Resolução da área de trabalho"), "desktop")]
	modes += [(tr("RES_" + r.upper(), r.replace("x", " x "), r.replace("x", " x ")), r) for r in ("1280x720", "1366x768", "1600x900", "1920x1080", "2560x1440", "3840x2160", "2560x1080", "3440x1440",
			  "1280x800", "1680x1050", "1920x1200", "1024x768", "1280x1024", "1600x1200")]
	modes += [(tr("MODE_CUSTOM", "Custom (r_customwidth)", "Personalizada (r_customwidth)"), "custom")]
	rows("set_video", 92, [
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
				  text=tr("DEFAULT_KEYS", "Use recommended keys", "Usar teclas recomendadas"), rsSub=tr("DEFAULT_KEYS_S", "Mouse 2 \u00b7 Mouse 3 \u00b7 G \u00b7 X \u00b7 F7 \u00b7 F8", "Mouse 2 \u00b7 Mouse 3 \u00b7 G \u00b7 X \u00b7 F7 \u00b7 F8"),
				  descText=tr("DEFAULT_KEYS_D", "Block on the right mouse button, alternate attack on the wheel button, grapple on G, kick on X if it is free, Resolve menu on F7, Photo mode on F8.",
							  "Bloqueio no botão direito, ataque alternativo no botão da rodinha, gancho no G, chute no X se ele estiver livre, menu do Resolve no F7, Photo mode no F8."),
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
	])
	# --- interface
	rows("set_ui", 92, [
		dict(kind="sec", text=tr("S_UI", "Interface", "Interface")),
		dict(kind="multi", text=tr("O_LANG", "Language", "Idioma"), cvar="ui_rsLang", cvarStrList=[(tr("LANG_EN", "English", "English"), "en"), (tr("LANG_PT", "Portugu\u00eas", "Portugu\u00eas"), "pt")],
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
	m.onOpen = ["uiScript loadControls", "uiScript rs_displayGet"] + show(start, "keys_resolve" if start == "keys" and name.endswith("_rs") else None)
	return m


# ------------------------------------------------------------------ menu do Resolve
def resolve_menu():
	m = Menu("resolve", True, "Menu do Resolve (F7 ou /rs_menu)")
	esc = ["uiScript rs_close"]
	m.onClose = ["uiScript saveControls"]
	m.onESC = ['play "sound/interface/esc.wav"'] + esc
	background(m, False)
	title(m, "Resolve", tr("BACK", "Back", "Voltar"), esc,
		  tr("RS_SUB", "combat options", "opções do combate"))
	cats = [("rules", tr("RC_RULES", "Rules", "Regras")), ("combat", tr("RC_COMBAT", "Combat", "Combate")), ("hud", tr("RC_HUD", "HUD", "HUD")),
			("crosshair", tr("RC_CROSS", "Crosshair", "Mira")),
			("guns", tr("RC_GUNS", "Firearms", "Armas de fogo")),
			("pistol", tr("RC_PISTOL", "Saber & Blaster Pistol", "Saber & Blaster Pistol")),
			("feel", tr("RC_FEEL", "Guard and Posture", "Guarda e Postura")),
			("duel", tr("RC_DUEL", "Duels", "Duelos")),
			("arena", tr("RC_ARENA", "Arena", "Arena")),
			("fx", tr("RC_FX", "Effects", "Efeitos")),
			("camera", tr("IG_CAMERA", "Camera", "Câmera")),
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
			(tr("BOTS_2", "Knight", "Cavaleiro"), 2), (tr("BOTS_3", "Master", "Mestre"), 3),
			(tr("BOTS_4", "Grand Master", "Grão-Mestre"), 4)]
	sx = X
	for lab, v in segs:
		w = (W - 4 * 6) / 5
		m.add(name="bots_%d" % v, group="rs_rules", type=T_BUTTON, style=SEGMENT, r=(sx, 192, w, 20), visible=0, text=lab,
			  rsSel=("rs_botSkill", str(v)),
			  descText=tr("BOTS_D", "How bots fight: block timing, spacing, feints. The /addbot level picks it per bot (5 = Grand Master).",
						  "Como os bots lutam: tempo do bloqueio, distância, fintas. O nível do /addbot escolhe por bot (5 = Grão-Mestre)."),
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
	# combate (1.3.2): regras do servidor, uma por cvar
	yy = 92

	def pct(*v):
		return [(tr("CB_P%d" % n, "%d%%" % n, "%d%%" % n), n) for n in v]

	def secs(*v):
		return [(tr("CB_S%d" % n, ("%g s" % (n / 1000)), ("%g s" % (n / 1000)).replace(".", ",")), n) for n in v]
	combat = [("sec", tr("CB_GUARD", "Guard", "Guarda")),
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
		  (T_MULTI, tr("CB_DECAY", "Falls per second", "Cai por segundo"), dict(cvar="rs_postureDecay", cvarFloatList=[(tr("CB_D%d" % n, str(n), str(n)), n) for n in range(1, 7)]),
		   tr("CB_DECAY_D", "Faster in guard standing still or walking; slower running, swinging or wounded.", "Mais rápido na guarda, parado ou devagar; mais lento correndo, golpeando ou ferido."))]
	for i, it in enumerate(combat):
		if it[0] == "sec":
			yy += 3 if i else 0
			m.add(group="rs_combat", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=it[1])
			yy += 15
			continue
		t, lab, extra, desc = it
		m.add(name="combat_%d" % i, group="rs_combat", type=t, style=ROW, r=(X, yy, W, 19), visible=0, text=lab, descText=desc, action=[SND], **extra)
		yy += 19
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
		(T_MULTI, tr("H_FLASH", "Perfect block flash", "Flash do perfeito"), dict(cvar="rs_hudFlash",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("FLASH_1", "Screen edge", "Borda da tela"), 1), (tr("FLASH_2", "Crosshair", "Mira"), 2)]),
		 tr("H_FLASH_D", "Flash on a perfect block, and in red when your posture breaks: around the screen, a ring opening from the crosshair, or none.",
			"Clarão no bloqueio perfeito, e em vermelho quando a sua postura quebra: na borda da tela, um anel que abre a partir da mira, ou nenhum.")),
		(T_MULTI, tr("H_TIMING", "Training display", "Modo treino"), dict(cvar="rs_hudTiming", cvarFloatList=on_off),
		 tr("H_TIMING_D", "Shows the block timing and the last 10 blocks.", "Mostra o tempo de cada bloqueio e os últimos 10.")),
		(T_MULTI, tr("H_CB", "Colorblind mode", "Modo daltônico"), dict(cvar="rs_hudColorblind", cvarFloatList=on_off),
		 tr("H_CB_D", "Patterns instead of colors.", "Padrões no lugar das cores.")),
		(T_SLIDER, tr("H_SCALE", "Size", "Tamanho"), dict(cvarFloat=("rs_hudScale", 1, 0.5, 2)),
		 tr("H_SCALE_D", "Size of every Resolve HUD element.", "Tamanho de todos os elementos da HUD do Resolve.")),
		(T_SLIDER, tr("H_CHAT", "Chat size", "Tamanho do chat"), dict(cvarFloat=("rs_hudChatScale", 1, 0.5, 2)),
		 tr("H_CHAT_D", "Size of the chat text (/rs_hudChatScale).", "Tamanho do texto do chat (/rs_hudChatScale).")),
	]
	for i, (t, lab, extra, desc) in enumerate(hud_rows):
		m.add(name="hud_%d" % i, group="rs_hud", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc,
			  action=[SND], **extra)
		yy += 21
	# mira (1.1.1)
	m.add(group="rs_crosshair", style=SECTION, r=(X, 94, W, 14), visible=0, decoration=True, text=tr("RC_CROSS", "Crosshair", "Mira"))
	m.add(name="crosslist", group="rs_crosshair", type=T_LISTBOX, style=IMAGELIST, r=(X, 112, W, 110), visible=0, feeder=0x60, elementwidth=36,
		  elementheight=36, elementtype=1, text=tr("X_LIST", "Crosshair", "Mira"),
		  descText=tr("X_LIST_D", "Click to choose; the first one hides it. Your own images: PNG or TGA in resolve/gfx/crosshairs. Crosshair mods (.pk3) also show up here.",
					  "Clique para escolher; a primeira esconde a mira. Suas imagens: PNG ou TGA em resolve/gfx/crosshairs. Mods de mira (.pk3) também aparecem aqui."), action=[SND])
	yy = 229
	own = dict(cvarTest="rs_crosshairColor", hideCvar=["0"])
	cross_rows = [
		(T_SLIDER, tr("X_SIZE", "Size", "Tamanho"), dict(cvarFloat=("cg_crosshairSize", 24, 6, 64)), tr("X_SIZE_D", "Size of the crosshair.", "Tamanho da mira.")),
		(T_SLIDER, tr("X_ALPHA", "Opacity", "Opacidade"), dict(cvarFloat=("rs_crosshairAlpha", 1, 0.1, 1)), tr("X_ALPHA_D", "How solid the crosshair looks.", "O quanto a mira é opaca.")),
		(T_MULTI, tr("X_DYN", "Follows the aim point", "Acompanha o ponto mirado"), dict(cvar="cg_dynamicCrosshair", cvarFloatList=on_off),
		 tr("X_DYN_D", "On: sits where your attack really goes, in third person too. Off: always in the center.", "Ligado: fica onde o ataque vai de verdade, também em terceira pessoa. Desligado: sempre no centro.")),
		(T_MULTI, tr("X_ATTACK", "During saber swings", "Durante o golpe"), dict(cvar="rs_crosshairAttack",
			cvarFloatList=[(tr("X_HIDE", "Hidden", "Escondida"), 0), (tr("X_SHOW", "Shown", "À mostra"), 1)]),
		 tr("X_ATTACK_D", "Hides the crosshair while you swing the saber.", "Esconde a mira enquanto você golpeia com o sabre.")),
		(T_MULTI, tr("H_FLASH", "Perfect block flash", "Flash do perfeito"), hud_rows[5][2], hud_rows[5][3]),
		(T_MULTI, tr("X_COLOR", "Color", "Cor"), dict(cvar="rs_crosshairColor",
			cvarFloatList=[(tr("X_C0", "By target", "Pelo alvo"), 0), (tr("X_C1", "Mine", "Minha"), 1), (tr("X_C2", "Mine + target", "Minha + alvo"), 2)]),
		 tr("X_COLOR_D", "By target: white, red on enemies, green on allies. Mine: always your color. Mine + target: yours, and by target when someone is in sight.",
			"Pelo alvo: branca, vermelha no inimigo, verde no aliado. Minha: sempre a sua cor. Minha + alvo: a sua, e pelo alvo quando há alguém na mira.")),
		(T_SLIDER, tr("X_R", "Red", "Vermelho"), dict(cvarFloat=("rs_crosshairR", 63, 0, 255), **own), tr("X_RGB_D", "Your crosshair color.", "A cor da sua mira.")),
		(T_SLIDER, tr("X_G", "Green", "Verde"), dict(cvarFloat=("rs_crosshairG", 224, 0, 255), **own), tr("X_RGB_D", "Your crosshair color.", "A cor da sua mira.")),
		(T_SLIDER, tr("X_B", "Blue", "Azul"), dict(cvarFloat=("rs_crosshairB", 255, 0, 255), **own), tr("X_RGB_D", "Your crosshair color.", "A cor da sua mira.")),
	]
	for i, (t, lab, extra, desc) in enumerate(cross_rows):
		m.add(name="cross_%d" % i, group="rs_crosshair", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc,
			  action=[SND], **extra)
		yy += 21
	# armas de fogo (1.2.0)
	yy = 94
	guns = [("sec", tr("G_AIM", "Aiming", "Na mira")),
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
		  ("sec", tr("RC_HUD", "HUD", "HUD")),
		  (T_MULTI, tr("G_SEL", "Weapon and Force strip", "Troca de armas e poderes"), dict(cvar="rs_hudSelect",
			cvarFloatList=[(tr("G_SEL0", "JKA", "Do JKA"), 0), (tr("G_SEL1", "Resolve", "Do Resolve"), 1)]),
		   tr("G_SEL_D", "The strip that appears when you change weapon, Force power or item.", "A tira que aparece ao trocar de arma, poder da Força ou item.")),
		  ("sec", tr("G_RULES", "Server rules", "Regras do servidor"))]
	for i, it in enumerate(guns):
		if it[0] == "sec":
			yy += 8 if i else 0
			m.add(group="rs_guns", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=it[1])
			yy += 18
			continue
		t, lab, extra, desc = it
		extra = dict(extra)
		extra.setdefault("action", [SND])
		m.add(name="guns_%d" % i, group="rs_guns", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc, **extra)
		yy += 21
	for i, (lab, cv, unit) in enumerate([(tr("KV_GSPREAD", "Spread in the air or running (degrees)", "Dispersão no ar ou correndo (graus)"), "rs_gunRunSpread", ""),
										 (tr("KV_GPERF", "Perfectly returned shot", "Tiro devolvido no perfeito"), "rs_gunPerfectMult", "%")]):
		m.add(name="gkv_%d" % i, group="rs_guns", style=KV, r=(X, yy, W, 20), visible=0, text=lab, cvar=cv, rsUnit=unit, decoration=True)
		yy += 21
	m.add(group="rs_guns", style=TEXT, r=(X, yy + 6, W, 36), visible=0, decoration=True, font=F_TEXT, textscale=0.68,
		  forecolor="0.949 0.965 0.98 0.5", autowrapped=True,
		  text=tr("G_NOTE", "Hold block to aim (you walk): attack shoots, alternate attack is the special shot. Without aiming: attack punches, alternate attack kicks.",
				  "Segure o bloqueio para mirar (você anda): ataque atira, ataque alternativo é o tiro especial. Sem mirar: ataque é soco, alternativo é chute."))
	# sabre e pistola (1.2.2)
	yy = 94
	pistol = [("sec", tr("RC_PISTOL", "Saber & Blaster Pistol", "Saber & Blaster Pistol")),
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
			  "Para qual ombro a câmera vai enquanto você mira. A pistola fica na mão esquerda. Precisa da câmera no ombro (Armas de fogo)."))]
	for i, it in enumerate(pistol):
		if it[0] == "sec":
			yy += 8 if i else 0
			m.add(group="rs_pistol", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=it[1])
			yy += 18
			continue
		t, lab, extra, desc = it
		m.add(name="pistol_%d" % i, group="rs_pistol", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc, action=[SND], **extra)
		yy += 21
	m.add(group="rs_pistol", style=TEXT, r=(X, yy + 6, W, 48), visible=0, decoration=True, font=F_TEXT, textscale=0.68,
		  forecolor="0.949 0.965 0.98 0.5", autowrapped=True,
		  text=tr("P_NOTE", "Hold alternate attack to draw the pistol and aim; attack shoots. Block drops the aim and raises the guard at once. Zoom and reticle are the ones in Firearms.",
				  "Segure o ataque alternativo para puxar a pistola e mirar; o ataque atira. O bloqueio desfaz a mira e ergue a guarda na hora. O zoom e a mira da arma são os de Armas de fogo."))
	# duelos, dimensões e mensagens automáticas (1.3.0)
	yy = 94
	msg = dict(maxChars=100, maxPaintChars=26)
	msg_d = tr("D_MSG_D", "Sent by itself in the chat. Empty: nothing is sent. {name} becomes your opponent's name.",
			   "Vai sozinha para o chat. Vazia: nada é enviado. {nome} vira o nome do adversário.")
	duel = [("sec", tr("D_SEC", "Private duels", "Duelos privados")),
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
		   tr("D_TO_D", "Who reads the three duel messages.", "Quem lê as três mensagens de duelo."))]
	for i, it in enumerate(duel):
		if it[0] == "sec":
			yy += 6 if i else 0
			m.add(group="rs_duel", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=it[1])
			yy += 18
			continue
		t, lab, extra, desc = it
		m.add(name="duel_%d" % i, group="rs_duel", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc, action=[SND], **extra)
		yy += 21
	yy += 6
	m.add(group="rs_duel", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text="@RS_G_RULES")
	yy += 18
	m.add(group="rs_duel", style=TEXT, r=(X, yy, W, 26), visible=0, decoration=True, font=F_TEXT, textscale=0.68,
		  forecolor="0.949 0.965 0.98 0.7", autowrapped=True,
		  text=tr("D_DIM2", "Duel: a copy of the map just for the two who accepted. Nobody else's blows, shots, Force or sounds reach them. The winner returns with full health.",
				  "Duelo: o mesmo mapa, só para os dois que aceitaram. Golpes, tiros, Força e sons dos outros não chegam lá. Quem vence volta com a vida cheia."))
	yy += 26
	for i, (lab, cv, unit) in enumerate([(tr("KV_DCALM", "Without fighting before a duel", "Sem lutar antes de duelar"), "rs_duelCalm", "ms"),
										 (tr("KV_DDIST", "Distance that cancels the duel", "Distância que cancela o duelo"), "rs_duelDistance", "")]):
		m.add(name="dkv_%d" % i, group="rs_duel", style=KV, r=(X, yy, W, 18), visible=0, text=lab, cvar=cv, rsUnit=unit, decoration=True)
		yy += 18
	# Arena (1.3.1)
	yy = 94
	m.add(group="rs_arena", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=tr("A_SEC", "Change dimension", "Trocar de dimensão"))
	yy += 18
	bots_d = tr("A_BOTS_D", "Takes you there if you are not in the Arena yet, and brings the nearest bots along. The others stay in the Main dimension.",
				"Leva você para lá, se ainda não estiver na Arena, e os bots mais perto vão junto. Os outros ficam na Principal.")
	for key, lab, cmd, desc in (
		("go", tr("A_GO", "Go to the Arena / back to the Main", "Ir para a Arena / voltar à Principal"), "rs_dim",
		 tr("A_GO_D", "The same map in another dimension, only with those who came in. Bots stay where they are.",
			"O mesmo mapa em outra dimensão, só com quem entrou nela. Os bots ficam onde estão.")),
		("b1", tr("A_B1", "Arena with 1 bot", "Arena com 1 bot"), "rs_dim arena 1", bots_d),
		("b3", tr("A_B3", "Arena with 3 bots", "Arena com 3 bots"), "rs_dim arena 3", bots_d),
		("ball", tr("A_BALL", "Arena with every bot", "Arena com todos os bots"), "rs_dim arena 32", bots_d),
		("mall", tr("A_MALL", "Main with every bot", "Principal com todos os bots"), "rs_dim main 32",
		 tr("A_MALL_D", "Takes you to the Main dimension, if you are not there yet, and brings back every bot left in the Arena.",
			"Leva você à Principal, se ainda não estiver nela, e traz de volta todos os bots que ficaram na Arena."))):
		m.add(name="arena_" + key, group="rs_arena", type=T_BUTTON, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc,
			  action=[SND, "uiScript rs_close", 'exec "%s"' % cmd])
		yy += 21
	yy += 8
	m.add(group="rs_arena", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=tr("D_DIM", "Dimensions", "Dimensões"))
	yy += 18
	for lab in (tr("D_DIM1", "Main: the map's open combat, with everyone.", "Principal: o combate livre do mapa, com todo mundo."),
				tr("D_DIM3", "Arena: free combat too, but only with those who came in. The Main one can't see, hear or hit it. FFA and Team FFA.",
				   "Arena: também é combate livre, mas só com quem entrou. A Principal não vê, não ouve e não acerta. FFA e Team FFA."),
				tr("D_DIM4", "Duel: just the two who accepted. Started in the Arena, it ends in the Arena.",
				   "Duelo: só os dois que aceitaram. Começado na Arena, termina na Arena.")):
		m.add(group="rs_arena", style=TEXT, r=(X, yy, W, 26), visible=0, decoration=True, font=F_TEXT, textscale=0.72,
			  forecolor="0.949 0.965 0.98 0.7", autowrapped=True, text=lab)
		yy += 28 if "DIM3" in lab else 18
	yy += 6
	m.add(group="rs_arena", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text="@RS_G_RULES")
	yy += 18
	m.add(name="akv_0", group="rs_arena", style=KV, r=(X, yy, W, 20), visible=0, text=tr("KV_ACALM", "Without fighting a player before changing", "Sem lutar com alguém antes de trocar"),
		  cvar="rs_arenaCalm", rsUnit="ms", decoration=True)
	# peso da guarda, Postura crítica e perfeito (1.3.1)
	yy = 94
	feel = [("sec", tr("FE_GUARD", "Weight of the guard", "Peso da guarda")),
		  (T_MULTI, tr("FE_SHAKE", "Camera shake", "Tremor da câmera"), dict(cvar="rs_shake",
			cvarFloatList=[(tr("OFF", "Off", "Desligado"), 0), (tr("FE_S1", "Light", "Leve"), 0.5), (tr("FE_S2", "Normal", "Normal"), 1), (tr("FE_S3", "Strong", "Forte"), 1.5)]),
		   tr("FE_SHAKE_D", "Every block shakes the view a little, more as your Posture fills up, above all after 80. A perfect block and a broken guard shake it the most. Your aim does not move.",
			  "Cada defesa treme um pouco a vista, mais conforme a sua Postura enche, principalmente depois de 80. O perfeito e a guarda quebrada tremem mais. A sua mira não sai do lugar.")),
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
	for i, it in enumerate(feel):
		if it[0] == "sec":
			yy += 10 if i else 0
			m.add(group="rs_feel", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=it[1])
			yy += 18
			continue
		t, lab, extra, desc = it
		m.add(name="feel_%d" % i, group="rs_feel", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc, action=[SND], **extra)
		yy += 21
	# efeitos: lâmina, rastro e morte (1.0.4)
	yy = 94
	fx = [("sec", tr("FX_BLADE", "Saber blade", "Lâmina do sabre")),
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
	for i, it in enumerate(fx):
		if it[0] == "sec":
			yy += 10 if i else 0
			m.add(group="rs_fx", style=SECTION, r=(X, yy, W, 14), visible=0, decoration=True, text=it[1])
			yy += 18
			continue
		t, lab, extra, desc = it
		extra = dict(extra)
		extra.setdefault("action", [SND])
		m.add(name="fx_%d" % i, group="rs_fx", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc, **extra)
		if lab == "@RS_FX_TIME":	# o rastro preciso tem a sua própria duração, na mesma linha
			m.add(name="fx_time_sharp", group="rs_fx", type=t, style=ROW, r=(X, yy, W, 20), visible=0, text=lab, descText=desc, action=[SND],
				  cvarFloat=("rs_trailTimeSharp", 10, 3, 40), rsUnit="ms", cvarTest="rs_trail", showCvar=["3"])
		yy += 21
	m.add(group="rs_fx", style=TEXT, r=(X, yy + 6, W, 24), visible=0, decoration=True, font=F_TEXT, textscale=0.68,
		  forecolor="0.949 0.965 0.98 0.5", autowrapped=True,
		  text=tr("FX_NOTE", "Blade color, including your own RGB color: Character > Saber.",
				  "Cor da lâmina, inclusive a cor livre em RGB: Personagem > Sabre."))
	# câmera (1.0.4)
	yy = camera_block(m, X, 94, W, group="rs_camera")
	m.add(group="rs_camera", style=TEXT, r=(X, yy + 6, W, 24), visible=0, decoration=True, font=F_TEXT, textscale=0.68,
		  forecolor="0.949 0.965 0.98 0.5", autowrapped=True,
		  text=tr("CAM_NOTE", "In game, Esc > Camera shows these settings with the game in view. Photo mode: F8 in game.",
				  "No jogo, Esc > Câmera mostra estes ajustes com o jogo à vista. Photo mode: F8 dentro do jogo."))
	# teclas
	m.add(group="rs_keys", style=SECTION, r=(X, 94, W, 14), visible=0, decoration=True, text=tr("C_KEYS", "Keys", "Teclas"))
	yy = 112
	for c, l, d in bind_rows()[-1][2]:
		m.add(group="rs_keys", type=T_BIND, style=ROW, r=(X, yy, W, 20), visible=0, cvar=c, text=l, descText=d, action=[SND])
		yy += 21
	m.add(name="rs_defaultkeys", group="rs_keys", type=T_BUTTON, style=GHOST, r=(X, yy + 8, W, 24), visible=0, rsColor=AMBER,
		  text=tr("DEFAULT_KEYS", "Use recommended keys", "Usar teclas recomendadas"), rsSub=tr("DEFAULT_KEYS_S", "Mouse 2 \u00b7 Mouse 3 \u00b7 G \u00b7 X \u00b7 F7 \u00b7 F8", "Mouse 2 \u00b7 Mouse 3 \u00b7 G \u00b7 X \u00b7 F7 \u00b7 F8"),
		  descText=tr("DEFAULT_KEYS_D", "Block on the right mouse button, alternate attack on the wheel button, grapple on G, kick on X if it is free, Resolve menu on F7, Photo mode on F8.",
					  "Bloqueio no botão direito, ataque alternativo no botão da rodinha, gancho no G, chute no X se ele estiver livre, menu do Resolve no F7, Photo mode no F8."),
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


# ------------------------------------------------------------------ etapa 2: demos, equipe, votação, criar partida, personagem
def side_note(m, x, y, w, title_ref, body_ref, anchor=RIGHT, h=120):
	m.add(name="note_t", style=SECTION, r=(x, y, w, 14), rsAnchor=anchor, text=title_ref, decoration=True)
	m.add(name="note_b", style=TEXT, r=(x, y + 22, w, h), rsAnchor=anchor, text=body_ref, font=F_TEXT, textscale=0.7,
		  forecolor="0.949 0.965 0.98 0.7", decoration=True, autowrapped=True)


def demos_menu():
	m = Menu("demo", True, "Demos gravadas")
	m.onOpen = ["uiScript LoadDemos", "setfocus demolist"]	# sem o LoadDemos a lista fica vazia
	esc = ['play "sound/interface/esc.wav"', "close demo", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, tr("DM_TITLE", "Demos", "Demos"), "@RS_BACK", esc[1:])
	run = ['play "sound/interface/button1.wav"', "close demo", "uiScript RunDemo"]
	m.add(name="demolist", type=T_LISTBOX, style=LIST, r=(40, 62, 540, 340), rsAnchor=STRETCH, feeder=10, elementwidth=120,
		  elementheight=20, elementtype=0,
		  rsSub=tr("DM_EMPTY", "No demos yet. Record one in a game with /record and stop with /stoprecord.",
				   "Nenhuma demo ainda. Grave numa partida com /record e pare com /stoprecord."),
		  doubleClick=run)
	side_note(m, 614, 62, 200, tr("DM_HOW", "Recording", "Gravando"),
			  tr("DM_HOW_D", "Type /record name in the console during a game and /stoprecord to finish. Demos are saved in the demos folder of the mod and show up here.",
				 "Digite /record nome no console durante a partida e /stoprecord para terminar. As demos ficam na pasta demos do mod e aparecem aqui."), h=110)
	m.add(name="begin", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT,
		  text=tr("DM_PLAY", "Play demo", "Assistir"), action=run)
	hints(m, tr("HINTS_DEMOS", "UP DOWN:choose|Enter:play|Esc:back", "UP DOWN:escolher|Enter:assistir|Esc:voltar"))
	return m


def panel_frame(m, x, y, w, h, title_ref):
	m.add(name="pn_bg", style=PANEL, r=(x, y, w, h), decoration=True)
	m.add(name="pn_t", style=SECTION, r=(x + 14, y + 12, w - 28, 14), text=title_ref, decoration=True)


def team_menu():
	m = Menu("ingame_join", False, "Equipe (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	m.onESC = ['play "sound/interface/esc.wav"', "close ingame_join"]
	x, y, w = 330, 104, 240
	panel_frame(m, x, y, w, 196, tr("TM_TITLE", "Team", "Equipe"))
	teams = ["6", "7", "8", "9"]
	opts = [
		(tr("TM_AUTO", "Auto", "Automática"), tr("TM_AUTO_D", "Joins the team with fewer players.", "Entra na equipe com menos jogadores."),
		 "cmd team free", None, dict(showCvar=teams)),
		(tr("TM_RED", "Red team", "Equipe vermelha"), None, "cmd team red", RED, dict(showCvar=teams)),
		(tr("TM_BLUE", "Blue team", "Equipe azul"), None, "cmd team blue", "0.3 0.55 1 1", dict(showCvar=teams)),
		(tr("TM_SPEC", "Spectate", "Assistir"), tr("TM_SPEC_D", "Watch without playing.", "Acompanhe sem jogar."),
		 "cmd team s", "0.6 0.65 0.7 1", dict(showCvar=teams)),
		(tr("TM_SINGLE", "Single duelist", "Duelista sozinho"), tr("TM_SINGLE_D", "Fight alone against the pair.", "Lute sozinho contra a dupla."),
		 "cmd duelteam single", None, dict(showCvar=["4"])),
		(tr("TM_DOUBLE", "Pair", "Dupla"), tr("TM_DOUBLE_D", "Fight in the pair against the single duelist.", "Lute na dupla contra o duelista sozinho."),
		 "cmd duelteam double", None, dict(showCvar=["4"])),
		(tr("TM_SPEC", "Spectate", "Assistir"), tr("TM_SPEC_D", "Watch without playing.", "Acompanhe sem jogar."),
		 "cmd team s", "0.6 0.65 0.7 1", dict(showCvar=["4"])),
		(tr("TM_JOIN", "Join the game", "Entrar no jogo"), tr("TM_JOIN_D", "Enter the arena as a fighter.", "Entre na arena para lutar."),
		 "cmd team free", None, dict(hideCvar=["4"] + teams)),
		(tr("TM_SPEC", "Spectate", "Assistir"), tr("TM_SPEC_D", "Watch without playing.", "Acompanhe sem jogar."),
		 "cmd team s", "0.6 0.65 0.7 1", dict(hideCvar=["4"] + teams)),
	]
	slot = {"6": 0, "4": 0, "x": 0}
	for i, (label, sub, cmd, col, vis) in enumerate(opts):
		key = "6" if "showCvar" in vis and vis["showCvar"] == teams else ("4" if "showCvar" in vis else "x")
		yy = y + 36 + slot[key] * 38
		slot[key] += 1
		kw = dict(name="team_%d" % i, type=T_BUTTON, style=CHOICE, r=(x + 14, yy, w - 28, 34), text=label, rsSub=sub,
				  cvarTest="ui_about_gametype", action=[SND, 'exec "%s"' % cmd, "uiScript closeingame"], **vis)
		if col:
			kw["rsColor"] = col
		m.add(**kw)
	return m


def vote_menu():
	m = Menu("ingame_vote", False, "Votar (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	m.onESC = ['play "sound/interface/esc.wav"', "close ingame_vote"]
	x, y, w = 330, 104, 240
	panel_frame(m, x, y, w, 120, tr("VT_TITLE", "Vote", "Votação"))
	m.add(name="yes", type=T_BUTTON, style=CHOICE, r=(x + 14, y + 36, w - 28, 34), text=tr("VT_YES", "Yes", "Sim"),
		  rsSub=tr("VT_YES_D", "Agree with the vote on screen.", "Concordo com a votação na tela."),
		  action=[SND, 'exec "vote yes"', "uiScript closeingame"])
	m.add(name="no", type=T_BUTTON, style=CHOICE, r=(x + 14, y + 74, w - 28, 34), text=tr("VT_NO", "No", "Não"),
		  rsSub=tr("VT_NO_D", "Disagree with the vote on screen.", "Discordo da votação na tela."), rsColor=RED,
		  action=[SND, 'exec "vote no"', "uiScript closeingame"])
	return m


def callvote_menu():
	m = Menu("ingame_callvote", False, "Pedir votacao (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	groups = ["cv_misc", "cv_type", "cv_map", "cv_kick"]
	hide_all = ["hide %s" % g for g in groups]
	m.onOpen = ["uiScript loadArenas", "uiScript resetmaplist"] + hide_all + ["show cv_misc"]
	m.onESC = ['play "sound/interface/esc.wav"', "close ingame_callvote"]
	x, y, w, h = 330, 104, 476, 300
	panel_frame(m, x, y, w, h, tr("CV_TITLE", "Call a vote", "Pedir votação"))
	tabs = [("cv_misc", tr("CV_GENERAL", "General", "Geral")), ("cv_type", tr("CV_MODE", "Mode", "Modo")),
			("cv_map", tr("CV_MAP", "Map", "Mapa")), ("cv_kick", tr("CV_KICK", "Kick", "Expulsar"))]
	tx = x + 14
	for g, label in tabs:
		m.add(name="tab_" + g, type=T_BUTTON, style=SEGMENT, r=(tx, y + 34, 86, 20), text=label, rsGroupSel=g,
			  action=[SND] + hide_all + ["show " + g])
		tx += 90
	cy = y + 64
	misc = [(tr("CV_RESTART", "Restart the map", "Reiniciar o mapa"), "callvote map_restart"),
			(tr("CV_NEXT", "Next map", "Próximo mapa"), "callvote nextmap"),
			(tr("CV_WARMUP", "Warm-up round", "Rodada de aquecimento"), "callvote g_doWarmup 1")]
	for i, (label, cmd) in enumerate(misc):
		m.add(name="cv_misc_%d" % i, group="cv_misc", type=T_BUTTON, style=CHOICE, r=(x + 14, cy + i * 38, w - 28, 34), text=label,
			  action=[SND, 'exec "cmd %s"' % cmd, "uiScript closeingame"])
	m.add(name="cv_type_row", group="cv_type", type=T_OWNERDRAW, ownerdraw=245, style=ROW, r=(x + 14, cy, w - 28, 22),
		  text=tr("CV_NEWMODE", "New mode", "Modo novo"), action=[SND])
	m.add(name="cv_type_go", group="cv_type", type=T_BUTTON, style=PRIMARY, r=(x + w - 154, y + h - 38, 140, 24),
		  text=tr("CV_CALL", "Call vote", "Pedir votação"), action=[SND, "uiScript voteGame", "uiScript closeingame"])
	m.add(name="cv_maplist", group="cv_map", type=T_LISTBOX, style=LIST, r=(x + 14, cy, 250, 186), feeder=4, elementwidth=120,
		  elementheight=18, elementtype=0, columns="1 2 190 172", action=[SND])
	m.add(name="cv_mapcard", group="cv_map", style=MAPCARD, r=(x + 274, cy, w - 288, 130), decoration=True)
	m.add(name="cv_map_go", group="cv_map", type=T_BUTTON, style=PRIMARY, r=(x + w - 154, y + h - 38, 140, 24),
		  text=tr("CV_CALL", "Call vote", "Pedir votação"), action=[SND, "uiScript voteMap", "uiScript closeingame"])
	m.add(name="cv_kicklist", group="cv_kick", type=T_LISTBOX, style=LIST, r=(x + 14, cy, w - 28, 186), feeder=7, elementwidth=120,
		  elementheight=18, elementtype=0, action=[SND])
	m.add(name="cv_kick_go", group="cv_kick", type=T_BUTTON, style=PRIMARY, r=(x + w - 154, y + h - 38, 140, 24),
		  text=tr("CV_CALL", "Call vote", "Pedir votação"), rsColor=RED, action=[SND, "uiScript voteKick", "uiScript closeingame"])
	return m


def create_menu():
	m = Menu("createserver", True, "Criar partida")
	m.onOpen = ["setcvartocvar password g_password", "uiScript loadArenas", "uiScript setBotButtons",
				"uiscript clampmaxplayers", "uiscript checkservername"]
	esc = ['play "sound/interface/esc.wav"', "close createserver", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, tr("CG_TITLE", "Create game", "Criar partida"), "@RS_BACK", esc[1:])
	snd = 'play "sound/interface/button1"'
	# coluna 1: regras
	x, w = 40, 250
	m.add(name="sec_game", style=SECTION, r=(x, 62, w, 14), text=tr("CG_GAME", "Game", "Partida"), decoration=True)
	rows = [
		dict(name="gametypefield", type=T_OWNERDRAW, ownerdraw=245, text=tr("CG_MODE", "Mode", "Modo"),
			 descText=tr("CG_MODE_D", "Game mode of the match.", "Modo de jogo da partida."), action=[snd, "uiScript setBotButtons"]),
		dict(name="expert", type=T_EDIT, cvar="sv_hostname", maxChars=32, text=tr("CG_NAME", "Server name", "Nome do servidor"),
			 action=[snd, "uiscript checkservername"]),
		dict(name="expert", type=9, cvar="bot_minplayers", maxChars=3, text=tr("CG_MINPLAYERS", "Fill with bots up to", "Completar com bots até"),
			 cvarTest="ui_netGameType", hideCvar=["4"], action=[snd]),
		dict(name="expert", type=T_YESNO, cvar="g_siegeTeamSwitch", text=tr("CG_TEAMSWITCH", "Team switching", "Trocar de equipe"),
			 cvarTest="ui_netGameType", showCvar=["4"], action=[snd]),
		dict(name="expert", type=9, cvar="sv_maxclients", maxChars=3, text=tr("CG_MAXPLAYERS", "Maximum players", "Jogadores no máximo"),
			 action=[snd]),
		dict(name="expert", type=T_YESNO, cvar="g_teamforcebalance", text=tr("CG_EVEN", "Even teams", "Equipes equilibradas"),
			 cvarTest="ui_netGameType", showCvar=["3", "4", "5"], action=[snd]),
		dict(name="normal", type=9, cvar="timelimit", maxChars=4, text=tr("CG_TIME", "Time limit (min)", "Tempo (min)"),
			 cvarTest="ui_netGameType", hideCvar=["1", "2", "4"], action=[snd]),
		dict(name="normal", type=9, cvar="fraglimit", maxChars=4, text=tr("CG_KILLS", "Kill limit", "Limite de abates"),
			 cvarTest="ui_netGameType", showCvar=["0", "3"], action=[snd]),
		dict(name="normal", type=9, cvar="capturelimit", maxChars=4, text=tr("CG_CAPS", "Capture limit", "Limite de capturas"),
			 cvarTest="ui_netGameType", showCvar=["5"], action=[snd]),
		dict(name="normal", type=9, cvar="duel_fraglimit", maxChars=4, text=tr("CG_DUELS", "Duel wins", "Vitórias no duelo"),
			 cvarTest="ui_netGameType", hideCvar=["0", "3", "4", "5"], action=[snd]),
		dict(name="difficultyfield", type=T_OWNERDRAW, ownerdraw=207, text=tr("CG_SKILL", "Bot skill", "Nível dos bots"),
			 cvarTest="ui_netGameType", hideCvar=["4"], action=[snd]),
	]
	# linhas que se excluem (siege x outros) dividem o mesmo lugar
	y = 82
	shared = {"g_siegeTeamSwitch": "bot_minplayers", "capturelimit": "fraglimit"}
	pos = {}
	for rw in rows:
		cv = rw.get("cvar")
		if cv in shared and shared[cv] in pos:
			yy = pos[shared[cv]]
		else:
			yy = y
			y += 24
		if cv:
			pos[cv] = yy
		m.add(style=ROW, r=(x, yy, w, 22), **rw)
	# coluna 2: mapa
	x2, w2 = 306, 270
	m.add(name="sec_map", style=SECTION, r=(x2, 62, w2, 14), text=tr("CG_MAP", "Map", "Mapa"), decoration=True)
	m.add(name="maplist", type=T_LISTBOX, style=LIST, r=(x2, 82, w2, 186), rsAnchor=STRETCH, feeder=4, elementwidth=120,
		  elementheight=18, elementtype=0, columns="1 2 196 172")
	m.add(name="mapcard", style=MAPCARD, r=(x2, 276, w2, 134), rsAnchor=STRETCH, decoration=True)
	# coluna 3: vagas (humano / bot / fechada); setBotButtons mostra a lista clicável ou a só de leitura
	x3, w3 = 594, 220
	m.add(name="sec_slots", style=SECTION, r=(x3, 62, w3, 14), rsAnchor=RIGHT, text=tr("CG_SLOTS", "Players", "Jogadores"), decoration=True)
	ods = [210, 215, 211, 216, 212, 217, 213, 218, 214, 219, 280, 283, 281, 284, 282, 285]
	for i, od in enumerate(ods):
		yy = 82 + i * 20
		lbl = "%d" % (i + 1)
		m.add(name="humanbotfield", type=T_OWNERDRAW, ownerdraw=od, style=ROW, r=(x3, yy, w3, 19), rsAnchor=RIGHT, text=lbl,
			  descText=tr("CG_SLOT_D", "Click to switch between human, a bot or closed.", "Clique para trocar entre humano, um bot ou fechada."),
			  action=[snd])
		m.add(name="humanbotnonfield", type=T_OWNERDRAW, ownerdraw=od, style=ROW, r=(x3, yy, w3, 19), rsAnchor=RIGHT, text=lbl,
			  decoration=True)
	# ações
	m.add(name="advanced", type=T_BUTTON, style=GHOST, r=(40, 414, 140, 22), text=tr("CG_ADVANCED", "Advanced", "Avançado"),
		  action=[SND, "close createserver", "open advancedcreateserver"])
	m.add(name="accept", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("CG_START", "Start", "Começar"),
		  action=[snd, "uiScript setSiegeNoBots", "uiScript weaponDisable", "uiScript StartServer",
				  "setcvartocvar password g_password", "close createserver"])
	hints(m, tr("HINTS_CREATE", "Enter:change|Esc:back", "Enter:mudar|Esc:voltar"))
	return m


# nomes das telas de personagem: menu principal ou dentro do jogo (lá os nomes são os do jogo,
# para o motor e as telas antigas acharem: ingame_player, ingame_player2, ingame_saber)
CHAR_MAIN = dict(model="playerMenu", custom="playerMenu2", saber="saberMenu", profile="playerProfile", force=None, home="main", ingame=False)
CHAR_GAME = dict(model="ingame_player", custom="ingame_player2", saber="ingame_saber", profile="ingame_profile", force="ingame_playerforce",
				 home="ingame", ingame=True)


def char_tabs(m, current, N=CHAR_MAIN):
	tabs = [(N["model"], tr("CH_TAB_MODEL", "Model", "Modelo")), (N["custom"], tr("CH_TAB_CUSTOM", "Custom", "Personalizar")),
			(N["saber"], tr("CH_TAB_SABER", "Saber", "Sabre"))]
	if N["force"]:
		tabs.append((N["force"], tr("CH_TAB_FORCE", "Force", "Força")))
	tabs.append((N["profile"], tr("CH_TAB_PROFILE", "Profile", "Perfil")))	# 1.3.1
	tw = 86 if N["force"] else 110
	x = 40
	for name, label in tabs:
		act = [SND]
		if current == N["saber"]:
			act.append('uiScript "updatesabercvars"')
		if current == N["custom"] and name != N["model"]:
			act.append('uiScript "updatecharmodel"')
		if name == N["force"]:
			act.append("uiScript updateForceStatus")
		act += ["close " + current, "open " + name]
		kw = dict(name="tab_" + name, type=T_BUTTON, style=SEGMENT, r=(x, 62, tw, 22), text=label, action=act)
		if name == current:
			kw["rsSel"] = ("", "")
			kw["action"] = [SND]
		m.add(**kw)
		x += tw + 4


def char_model(m):
	# o boneco 3D do personagem personalizado (cvar ui_char_model), grande à direita
	m.add(name="character", type=7, r=(140, 84, 1000, 1000), decoration=True,
		  raw=['model_g2anim\t\t"BOTH_WALK1"', 'asset_model\t\t"ui_char_model"', "model_angle\t\t180",
			   "model_g2mins\t\t-10 -15 -10", "model_g2maxs\t\t20 15 30", "model_rotation\t\t50", "model_fovx\t\t50",
			   "model_fovy\t\t50", "isCharacter\t\t1"])


# ------------------------------------------------------------------ perfil (1.3.1)
def profile_menu(N=CHAR_MAIN):
	"""os números do jogador (cvar rs_profile, contados no cgame; ui_resolve.c prepara as cvars ui_rsPf*)"""
	ing = N["ingame"]
	m = Menu(N["profile"], not ing, "Perfil: os seus numeros" + (" (no jogo)" if ing else ""))
	esc = ['play "sound/interface/esc.wav"', "close " + N["profile"], "open " + N["home"]]
	m.onOpen = ["uiScript rs_profileModel", "hide pf_confirm", "show pf_reset"]
	m.onESC = esc
	background(m, ing)
	m.add(name="character", type=7, r=(4, 128, 322, 322), decoration=True,
		  raw=['model_g2anim\t\t"BOTH_STAND1"', 'asset_model\t\t"models/players/kyle/model.glm"', "model_angle\t\t200",
			   "model_g2mins\t\t-10 -15 -10", "model_g2maxs\t\t20 15 30", "model_rotation\t\t50", "model_fovx\t\t50",
			   "model_fovy\t\t50", "isCharacter\t\t1"])
	title(m, tr("CH_TITLE", "Character", "Personagem"), tr("BACK_GAME", "Back", "Voltar") if ing else "@RS_BACK", esc[1:])
	char_tabs(m, N["profile"], N)
	m.add(name="me", style=PLAYERCARD, r=(40, 100, 220, 34), decoration=True)
	for i, l in enumerate([tr("PF_ALL", "All", "Tudo"), tr("PF_PEOPLE", "Players", "Pessoas"), "Bots"]):
		m.add(name="who_%d" % i, type=T_BUTTON, style=SEGMENT, r=(622 + i * 65, 62, 62, 22), rsAnchor=RIGHT, text=l,
			  rsSel=("ui_rsPfWho", str(i)), action=[SND, "setcvar ui_rsPfWho %d" % i])
	x0, w, g = 320, 119, 6
	faint = "0.949 0.965 0.98 0.55"
	big = [(tr("PF_KILLS", "Kills", "Kills"), "ui_rsPfKills", dict(text=tr("PF_KILLS_S", "opponents defeated", "adversários derrotados"))),
		   (tr("PF_DUELS", "Duels won", "Duelos vencidos"), "ui_rsPfDuels", dict(cvar="ui_rsPfDuelsPct")),
		   (tr("PF_PB", "Perfect blocks", "Perfeitos"), "ui_rsPfPerfect", dict(cvar="ui_rsPfPerfectPct")),
		   (tr("PF_STREAK", "Best streak", "Melhor sequência"), "ui_rsPfStreak", dict(text=tr("PF_STREAK_S", "kills without dying", "kills sem morrer")))]
	for i, (label, cv, sub) in enumerate(big):
		x = x0 + i * (w + g)
		m.add(name="pfp%d" % i, style=PANEL, r=(x, 100, w, 62), rsAnchor=RIGHT, decoration=True)
		m.add(name="pfl%d" % i, style=TEXT, r=(x + 10, 107, w - 14, 10), rsAnchor=RIGHT, text=label, font=F_TEXTB, textscale=0.68, forecolor=faint, decoration=True)
		m.add(name="pfv%d" % i, style=TEXT, r=(x + 10, 119, w - 14, 26), rsAnchor=RIGHT, cvar=cv, font=F_DISPB, textscale=2.5,
			  forecolor="0.949 0.965 0.98 1", decoration=True)
		m.add(name="pfs%d" % i, style=TEXT, r=(x + 10, 148, w - 14, 9), rsAnchor=RIGHT, font=F_TEXT, textscale=0.6, forecolor="0.247 0.878 1 0.8", decoration=True, **sub)
	cw = 240
	for key, x, sec, rows in (
		("a", x0, tr("PF_COMBAT", "Combat", "Combate"), [
			(tr("PF_DEATHS", "Deaths", "Mortes"), "ui_rsPfDeaths"), (tr("PF_KD", "Kills per death", "Kills por morte"), "ui_rsPfKD"),
			(tr("PF_DEC", "Decisive blows", "Golpes decisivos"), "ui_rsPfDecisive"),
			(tr("PF_SHOT", "Returned shots that hit", "Tiros devolvidos que acertaram"), "ui_rsPfShots")]),
		("b", x0 + cw + 14, tr("PF_DU", "Duels", "Duelos"), [
			(tr("PF_DW", "Won", "Vencidos"), "ui_rsPfWon"), (tr("PF_DT", "Total", "Total"), "ui_rsPfTotal"),
			(tr("PF_DS", "Best win streak", "Melhor sequência de vitórias"), "ui_rsPfDuelStreak"),
			(tr("PF_DB", "Won without losing health", "Vencidos sem perder vida"), "ui_rsPfClean")])):
		m.add(name="pfsec_" + key, style=SECTION, r=(x, 182, cw, 14), rsAnchor=RIGHT, text=sec, decoration=True)
		for i, (lab, cv) in enumerate(rows):
			m.add(name="pfkv_%s%d" % (key, i), style=KV, r=(x, 202 + i * 21, cw, 20), rsAnchor=RIGHT, decoration=True, text=lab, cvar=cv)
	m.add(name="note", style=TEXT, r=(x0, 300, 494, 14), rsAnchor=RIGHT, font=F_TEXT, textscale=0.68, forecolor="0.949 0.965 0.98 0.45", decoration=True,
		  text=tr("PF_NOTE", "Saved on this computer. Only you can see it. Bots includes NPCs.", "Guardado neste computador. Só você vê. Bots inclui os NPCs."))
	m.add(name="reset", group="pf_reset", type=T_BUTTON, style=GHOST, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("PF_RESET", "Reset numbers", "Zerar números"),
		  action=[SND, "hide pf_reset", "show pf_confirm"])
	m.add(name="reset_q", group="pf_confirm", style=TEXT, r=(414, 410, 200, 26), rsAnchor=RIGHT, visible=0, textalign=2, font=F_TEXT, textscale=0.76,
		  forecolor="0.949 0.965 0.98 0.8", decoration=True, text=tr("PF_RESET_Q", "Erase all of them for good?", "Apagar todos de vez?"))
	m.add(name="reset_yes", group="pf_confirm", type=T_BUTTON, style=GHOST, r=(624, 410, 92, 26), rsAnchor=RIGHT, visible=0, rsColor=RED, text=tr("PF_RESET_Y", "Erase", "Apagar"),
		  action=[SND, "uiScript rs_profileReset", "hide pf_confirm", "show pf_reset"])
	m.add(name="reset_no", group="pf_confirm", type=T_BUTTON, style=GHOST, r=(722, 410, 92, 26), rsAnchor=RIGHT, visible=0, text=tr("PF_RESET_N", "Keep", "Manter"),
		  action=[SND, "hide pf_confirm", "show pf_reset"])
	hints(m, tr("HINTS_CHAR", "Enter:choose|Esc:back", "Enter:escolher|Esc:voltar"))
	return m


def char_done(m, N, update):
	"""botão da direita embaixo nas abas Personalizar e Sabre dentro do jogo: volta para Modelo, onde fica o Aplicar"""
	m.add(name="done", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("CH_DONE", "Done", "Pronto"),
		  descText=tr("CH_DONE_D", "Keep these choices and go back to Model to apply.", "Guarda estas escolhas e volta para Modelo para aplicar."),
		  action=[SND, update, "close " + m.name, "open " + N["model"]])


def player_menu(N=CHAR_MAIN):
	ing = N["ingame"]
	m = Menu(N["model"], not ing, "Personagem: nome, cor da equipe e modelo" + (" (no jogo)" if ing else ""))
	m.onOpen = ['uiScript update "ui_GetName"'] + (["uiScript updateForceStatus"] if ing else [])
	m.onClose = ['uiScript update "ui_SetName"'] + (["uiScript updateForceStatus"] if ing else [])
	esc = ['play "sound/interface/esc.wav"', "close " + N["model"], "open " + N["home"]]
	m.onESC = esc
	background(m, ing)
	title(m, tr("CH_TITLE", "Character", "Personagem"), tr("BACK_GAME", "Back", "Voltar") if ing else "@RS_BACK", esc[1:])
	char_tabs(m, N["model"], N)
	m.add(name="namefield", type=T_EDIT, style=ROW, r=(40, 94, 300, 22), cvar="ui_Name", maxChars=32,
		  text=tr("CH_NAME", "Name", "Nome"), descText=tr("CH_NAME_D", "Your name in the game. Colors with ^1 to ^7.", "Seu nome no jogo. Cores com ^1 a ^7."),
		  action=[SND])
	m.add(name="setcolor", type=T_OWNERDRAW, ownerdraw=287, style=ROW, r=(346, 94, 254, 22), rsAnchor=STRETCH,
		  text=tr("CH_TEAMCOLOR", "Team colors", "Cores da equipe"), action=[SND])
	m.add(name="sec_heads", style=SECTION, r=(40, 128, 560, 14), rsAnchor=STRETCH, text=tr("CH_MODELS", "Models", "Modelos"), decoration=True)
	m.add(name="headlist", type=T_LISTBOX, style=IMAGELIST, r=(40, 148, 560, 252), rsAnchor=STRETCH, feeder=12, elementwidth=62,
		  elementheight=62, elementtype=1, action=[SND])
	m.add(name="me", style=PLAYERCARD, r=(614, 94, 200, 34), rsAnchor=RIGHT, decoration=True)
	m.add(name="custom", type=T_BUTTON, style=CHOICE, r=(614, 140, 200, 44), rsAnchor=RIGHT,
		  text=tr("CH_CUSTOM", "Custom character", "Personagem próprio"),
		  rsSub=tr("CH_CUSTOM_D", "Species, colors, head, torso and legs.", "Espécie, cores, cabeça, tronco e pernas."),
		  action=[SND, "close " + N["model"], "open " + N["custom"]])
	m.add(name="saber", type=T_BUTTON, style=CHOICE, r=(614, 190, 200, 44), rsAnchor=RIGHT,
		  text=tr("CH_SABER", "Lightsaber", "Sabre de luz"),
		  rsSub=tr("CH_SABER_D", "Single, two sabers or staff; hilt and blade.", "Um, dois sabres ou bastão; cabo e lâmina."),
		  action=[SND, "close " + N["model"], "open " + N["saber"]])
	note_y = 252
	if ing:
		# Força: a tela de poderes do jogo (posto, lado e pontos), escondida nos modos em que ela não vale
		m.add(name="configforcebutton", type=T_BUTTON, style=CHOICE, r=(614, 240, 200, 44), rsAnchor=RIGHT,
			  text=tr("CH_FORCE", "The Force", "A Força"),
			  rsSub=tr("CH_FORCE_D", "Rank, side and powers.", "Posto, lado e poderes."),
			  cvarTest="ui_about_gametype", hideCvar=["1", "2"],
			  action=[SND, "uiScript updateForceStatus", "close " + N["model"], "open " + N["force"]])
		note_y = 302
	side_note(m, 614, note_y, 200, tr("CH_NOTE", "Tip", "Dica"),
			  tr("CH_NOTE_D", "Pick a model here, or build your own in Custom. Team colors show how it looks in team games.",
				 "Escolha um modelo aqui ou monte o seu em Personalizar. Cores da equipe mostram como fica nos jogos em equipe."), h=80)
	if ing:
		# mesmos nomes e grupos do original: o jogo mostra um ou outro (UI_UpdateForceStatus)
		m.add(name="applycurrent", group="playerapply", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT,
			  text=tr("CH_APPLY", "Apply", "Aplicar"),
			  descText=tr("CH_APPLY_D", "Apply the changes and go back to the game.", "Aplica as mudanças e volta ao jogo."),
			  action=[SND, 'uiScript setForce "none"', "uiScript closeingame"])
		m.add(name="applyjoin", group="playerforcejoin", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT,
			  text=tr("CH_JOIN", "Join game", "Entrar no jogo"),
			  descText=tr("CH_JOIN_D", "Apply the changes and join the game.", "Aplica as mudanças e entra no jogo."),
			  action=[SND, 'uiScript setForce "free"', "uiScript closeingame"])
	else:
		m.add(name="next", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("CH_NEXT", "Saber", "Sabre"),
			  action=[SND, "close all", "open saberMenu"])
	hints(m, tr("HINTS_CHAR", "Enter:choose|Esc:back", "Enter:escolher|Esc:voltar"))
	return m


def player2_menu(N=CHAR_MAIN):
	ing = N["ingame"]
	m = Menu(N["custom"], not ing, "Personagem proprio: especie, cor e partes" + (" (no jogo)" if ing else ""))
	m.onOpen = ['uiScript "getcharcvars"', 'uiScript "character"', "show heads", "hide torso", "hide lower"]
	if ing:
		m.onClose = ["uiScript updateForceStatus"]
	esc = ['play "sound/interface/esc.wav"', "close " + N["custom"], "open " + N["model"]]
	m.onESC = esc
	background(m, ing)
	char_model(m)
	title(m, tr("CH_TITLE", "Character", "Personagem"), "@RS_BACK", esc[1:])
	char_tabs(m, N["custom"], N)
	x, w = 40, 340
	m.add(name="speciesbut", type=T_MULTI, style=ROW, r=(x, 94, w, 22), text=tr("CH_SPECIES", "Species", "Espécie"),
		  cvar="ui_char_model", feeder=19, raw=["cvarStrList\t\tfeeder"],
		  action=[SND, 'uiScript "characterchanged"', 'uiScript "resetcharacterlistboxes"'])
	m.add(name="sec_color", style=SECTION, r=(x, 128, w, 14), text=tr("CH_COLOR", "Color", "Cor"), decoration=True)
	m.add(name="colorbox", group="tints", type=T_LISTBOX, style=IMAGELIST, r=(x, 148, w, 52), feeder=23, elementwidth=34,
		  elementheight=34, elementtype=1, raw=["horizontalscroll"], action=['play "sound/interface/choose_color.wav"'])
	m.add(name="sec_parts", style=SECTION, r=(x, 212, w, 14), text=tr("CH_PARTS", "Appearance", "Aparência"), decoration=True)
	parts = [("headbut", "heads", tr("CH_HEAD", "Head", "Cabeça")), ("torsobut", "torso", tr("CH_TORSO", "Torso", "Tronco")),
			 ("legsbut", "lower", tr("CH_LEGS", "Legs", "Pernas"))]
	px = x
	for nm, grp, label in parts:
		others = [g for _, g, _ in parts if g != grp]
		m.add(name=nm, type=T_BUTTON, style=SEGMENT, r=(px, 232, 110, 20), text=label, rsGroupSel=grp,
			  action=[SND, "show " + grp] + ["hide " + o for o in others])
		px += 115
	lists = [("headlistbox", "heads", 20, 'play "sound/interface/choose_head.wav"'),
			 ("torsolistbox", "torso", 21, 'play "sound/interface/choose_torso.wav"'),
			 ("lowerlistbox", "lower", 22, 'play "sound/interface/choose_head.wav"')]
	for nm, grp, fd, sndp in lists:
		m.add(name=nm, group=grp, type=T_LISTBOX, style=IMAGELIST, r=(x, 260, w, 96), feeder=fd, elementwidth=76,
			  elementheight=76, elementtype=1, forecolor="-1", raw=["horizontalscroll"], action=[sndp, 'uiScript "char_skin"'])
	if ing:
		char_done(m, N, 'uiScript "updatecharmodel"')
	else:
		m.add(name="next", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("CH_NEXT", "Saber", "Sabre"),
			  action=[SND, "close all", 'uiScript "updatecharmodel"', "open saberMenu"])
	hints(m, tr("HINTS_CHAR", "Enter:choose|Esc:back", "Enter:escolher|Esc:voltar"))
	return m


def trail_styles():
	return [(tr("TRAIL_RS", "Resolve", "Resolve"), 2), (tr("TRAIL_SHARP", "Precise", "Preciso"), 3), (tr("TRAIL_JKA", "Classic (JKA)", "Clássico (JKA)"), 1), (tr("TRAIL_OFF", "No trail", "Sem rastro"), 0)]


def saber_menu(N=CHAR_MAIN):
	ing = N["ingame"]
	m = Menu(N["saber"], not ing, "Sabre: tipo, cabo e cor da lamina" + (" (no jogo)" if ing else ""))
	m.onOpen = ["uiScript setsaberboxesandhilts", 'uiScript "getsabercvars"', 'uiScript "saber_hilt"', 'uiScript "saber_color"',
				'uiScript "saber2_hilt"', 'uiScript "saber2_color"', "uiScript getsaberhiltinfo"]
	esc = ['play "sound/interface/esc.wav"', 'uiScript "updatesabercvars"', "close " + N["saber"], "open " + N["model"]]
	m.onESC = esc
	background(m, ing)
	# lâminas em 3D à direita (o jogo monta o cabo e a cor pelas cvars ui_saber*)
	m.add(name="saber", type=7, r=(330, -70, 620, 620), decoration=True,
		  raw=['asset_model\t\t"models/weapons2/saber_reborn/saber_w.glm"', "isSaber\t\t\t1", "model_angle\t\t180",
			   "model_rotation\t\t20", "model_g2mins\t\t0 0 0", "model_g2maxs\t\t20 20 20", "model_fovx\t\t75", "model_fovy\t\t75"])
	m.add(name="saber2", type=7, r=(330, -40, 620, 620), decoration=True, cvarTest="ui_saber_type", hideCvar=["single", "staff"],
		  raw=['asset_model\t\t"models/weapons2/saber_reborn/saber_w.glm"', "isSaber2\t\t1", "model_angle\t\t180",
			   "model_rotation\t\t20", "model_g2mins\t\t0 0 0", "model_g2maxs\t\t20 20 20", "model_fovx\t\t75", "model_fovy\t\t75"])
	title(m, tr("CH_TITLE", "Character", "Personagem"), "@RS_BACK", esc[1:])
	char_tabs(m, N["saber"], N)
	x, w = 40, 300
	m.add(name="sec_type", style=SECTION, r=(x, 94, w, 14), text=tr("SB2_TYPE", "Type", "Tipo"), decoration=True)
	refresh = ['uiScript "saber_type"', 'uiScript "saber_hilt"', 'uiScript "saber_color"', 'uiScript "saber2_hilt"', 'uiScript "saber2_color"']
	types = [("typebut_single", "single", tr("SB2_SINGLE", "One saber", "Um sabre"), ['setcvar ui_saber "single_1"', 'setcvar ui_saber2 "none"']),
			 ("typebut_dual", "dual", tr("SB2_DUAL", "Two sabers", "Dois sabres"), ['setcvar ui_saber "single_1"', 'setcvar ui_saber2 "single_1"']),
			 ("typebut_staff", "staff", tr("SB2_STAFF", "Staff", "Bastão"), ['setcvar ui_saber "dual_1"', 'setcvar ui_saber2 "none"'])]
	tx = x
	for nm, val, label, extra in types:
		m.add(name=nm, type=T_BUTTON, style=SEGMENT, r=(tx, 114, 96, 22), text=label, rsSel=("ui_saber_type", val),
			  action=['play "sound/interface/choose_saber.wav"', 'setcvar ui_saber_type "%s"' % val] + refresh[:1] + extra + refresh[1:])
		tx += 100
	m.add(name="sec_hilt", style=SECTION, r=(x, 148, w, 14), text=tr("SB2_HILT", "Hilt", "Cabo"), decoration=True)
	hl = dict(type=T_LISTBOX, style=LIST, elementwidth=120, elementheight=18, elementtype=0, cvarTest="ui_saber_type")
	m.add(name="hiltbut", r=(x, 167, w, 78), feeder=0x2b, hideCvar=["staff", "dual"],
		  action=['play "sound/interface/choose_hilt.wav"', 'uiScript "setscreensaberhilt"', 'uiScript "saber_hilt"'], **hl)
	m.add(name="hiltbut_staves", r=(x, 167, w, 78), feeder=0x2c, hideCvar=["single", "dual"],
		  action=['play "sound/interface/choose_hilt.wav"', 'uiScript "setscreensaberstaff"', 'uiScript "saber_hilt"'], **hl)
	m.add(name="hiltbut1", r=(x, 167, w // 2 - 3, 78), feeder=0x2b, hideCvar=["single", "staff"],
		  action=['play "sound/interface/choose_hilt.wav"', 'uiScript "setscreensaberhilt1"', 'uiScript "saber_hilt"'], **hl)
	m.add(name="hiltbut2", r=(x + w // 2 + 3, 167, w // 2 - 3, 78), feeder=0x2b, hideCvar=["single", "staff"],
		  action=['play "sound/interface/choose_hilt.wav"', 'uiScript "setscreensaberhilt2"', 'uiScript "saber2_hilt"'], **hl)
	m.add(name="sec_color", style=SECTION, r=(x, 250, w, 14), text=tr("SB2_KYBER", "Kyber crystal", "Cristal kyber"), decoration=True)
	colors = [("blue", "0.25 0.55 1 1"), ("green", "0.25 1 0.35 1"), ("orange", "1 0.55 0.1 1"), ("purple", "0.75 0.3 1 1"),
			  ("yellow", "1 0.92 0.2 1"), ("red", "1 0.15 0.18 1"), ("rgb", "1 1 1 1")]
	for row, (cv, suffix) in enumerate((("ui_saber_color", ""), ("ui_saber2_color", "2"))):
		yy = 268 + row * 38
		extra = dict(cvarTest="ui_saber_type", hideCvar=["single", "staff"]) if row else {}
		for i, (cn, rgb) in enumerate(colors):
			m.add(name="%sicon%s" % (cn, suffix), type=T_BUTTON, style=SWATCH, r=(x + i * 43, yy, 38, 30), rsColor=rgb,
				  rsSel=(cv, cn), action=['play "sound/interface/choose_blade.wav"', 'setcvar %s "%s"' % (cv, cn)], **extra)
	# 1.1.0: conjunto de estilos de luta, só com um sabre (no lugar da segunda fila de cristais)
	m.add(name="sec_style", style=SECTION, r=(x, 311, w, 14), decoration=True, text=tr("SB2_STYLES", "Fighting styles", "Estilos de luta"),
		  cvarTest="ui_rsStyleShow", hideCvar=["0"])
	for i, (val, lab) in enumerate((("0", tr("ST_CLASSIC", "Classic", "Clássico")), ("4", "Desann + 1"), ("5", "Tavion + 1"), ("6", tr("ST_PISTOL", "Saber & Blaster Pistol", "Saber & Blaster Pistol")))):
		m.add(name="style_%s" % val, type=T_BUTTON, style=SEGMENT, r=(x + [0, 66, 134, 202][i], 329, [62, 64, 64, 98][i], 20), text=lab, rsSel=("rs_styleMain", val),
			  cvarTest="ui_rsStyleShow", hideCvar=["0"], action=['play "sound/interface/choose_saber.wav"', 'setcvar rs_styleMain "%s"' % val])
	m.add(name="style_note", style=TEXT, r=(x + 2, 355, w, 16), decoration=True, font=F_TEXT, textscale=0.68, forecolor="0.949 0.965 0.98 0.5", cvarTest="ui_rsStyleShow", showCvar=["1"],
		  text=tr("ST_CLASSIC_D", "The style key goes through Fast, Medium and Strong.", "A tecla de estilo passa por Rápido, Médio e Forte."))
	for i, (val, lab) in enumerate((("1", tr("ST_FAST", "Fast", "Rápido")), ("2", tr("ST_MEDIUM", "Medium", "Médio")), ("3", tr("ST_STRONG", "Strong", "Forte")))):
		m.add(name="stylepair_%s" % val, type=T_BUTTON, style=SEGMENT, r=(x + i * 100, 353, 96, 20), text=lab, rsSel=("rs_stylePair", val),
			  cvarTest="ui_rsStyleShow", showCvar=["2"], action=['play "sound/interface/choose_saber.wav"', 'setcvar rs_stylePair "%s"' % val])
	# 1.2.2: Saber & Blaster Pistol usa os golpes de um dos dois; pose e câmera ficam em F7 > Saber & Blaster Pistol
	for i, (val, lab) in enumerate((("4", "Desann"), ("5", "Tavion"))):
		m.add(name="stylepistol_%s" % val, type=T_BUTTON, style=SEGMENT, r=(x + i * 152, 353, 148, 20), text=lab, rsSel=("rs_pistolStyle", val),
			  cvarTest="ui_rsStyleShow", showCvar=["3"], action=['play "sound/interface/choose_saber.wav"', 'setcvar rs_pistolStyle "%s"' % val])
	# cor livre: barras embaixo da prévia, na coluna do sabre que está com o cristal RGB
	rx, rw, ry = 372, 284, 352
	rgbs = [("R", "0.95 0.25 0.25 1", tr("SB2_RED", "Red", "Vermelho")), ("G", "0.3 0.9 0.35 1", tr("SB2_GREEN", "Green", "Verde")),
			("B", "0.35 0.55 1 1", tr("SB2_BLUE", "Blue", "Azul"))]
	m.add(name="sec_rgb", style=SECTION, r=(rx, ry, rw, 14), decoration=True, text=tr("SB2_RGB", "Your own color (RGB)", "Cor livre (RGB)"),
		  cvarTest="ui_rsRgbShow", hideCvar=["0"])
	half = (rw - 12) // 2
	for i, (ch, col, lab) in enumerate(rgbs):
		for suffix, n, sx, sw, when in (("", 1, rx, rw, ["s1"]), ("_l", 1, rx, half, ["d1", "d12"]), ("_r", 2, rx + half + 12, half, ["d2", "d12"])):
			m.add(name="rgb_%s%s" % (ch.lower(), suffix), type=T_SLIDER, style=ROW, r=(sx, ry + 18 + i * 20, sw, 19), rsColor=col,
				  text=lab if suffix == "" else "%s%d" % (ch, n), cvarFloat=("ui_rs%s%d" % (ch, n), 0, 0, 255),
				  cvarTest="ui_rsRgbShow", showCvar=when, action=['play "sound/interface/button1.wav"'])
	# rastro
	m.add(name="sec_trail", style=SECTION, r=(x, 382, w, 14), text=tr("SB2_TRAIL", "Trail", "Rastro"), decoration=True)
	m.add(name="trail", type=T_MULTI, style=ROW, r=(x, 399, w, 20), text=tr("SB2_TRAIL_STYLE", "Style", "Estilo"), cvar="rs_trail",
		  cvarFloatList=trail_styles(), action=['play "sound/interface/button1.wav"'])
	m.add(name="trail_time", type=T_SLIDER, style=ROW, r=(x, 420, w, 20), text=tr("SB2_TRAIL_TIME", "Length", "Duração"),
		  cvarFloat=("rs_trailTime", 18, 8, 60), rsUnit="ms", cvarTest="rs_trail", showCvar=["2"], action=['play "sound/interface/button1.wav"'])
	m.add(name="trail_time_sharp", type=T_SLIDER, style=ROW, r=(x, 420, w, 20), text="@RS_SB2_TRAIL_TIME",
		  cvarFloat=("rs_trailTimeSharp", 10, 3, 40), rsUnit="ms", cvarTest="rs_trail", showCvar=["3"], action=['play "sound/interface/button1.wav"'])
	if ing:
		char_done(m, N, 'uiScript "updatesabercvars"')
	else:
		m.add(name="apply", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("SB2_APPLY", "Apply", "Aplicar"),
			  action=[SND, 'uiScript "updatesabercvars"', "close saberMenu", "open main"])
	hints(m, tr("HINTS_CHAR", "Enter:choose|Esc:back", "Enter:escolher|Esc:voltar"))
	return m


tr("SKILL_1", "Initiate", "Iniciado")
tr("SKILL_2", "Padawan", "Padawan")
tr("SKILL_3", "Jedi", "Jedi")
tr("SKILL_4", "Jedi Knight", "Cavaleiro Jedi")
tr("SKILL_5", "Jedi Master", "Mestre Jedi")
tr("TC_RED", "Red", "Vermelha")
tr("TC_BLUE", "Blue", "Azul")
tr("TC_DEFAULT", "Default", "Padrão")
tr("CG_CLOSED", "Closed", "Fechada")
tr("CG_HUMAN", "Human", "Humano")


# ------------------------------------------------------------------ 1.0: telas que faltavam
def addbot_menu():
	"""Adicionar bot (dentro do jogo): painel ao lado do menu lateral, mesmos ownerdraws do original"""
	m = Menu("ingame_addbot", False, "Adicionar bot (dentro do jogo)")
	m.props.append("outOfBoundsClick")
	m.onESC = ['play "sound/interface/esc.wav"', "close ingame_addbot"]
	x, y, w = 330, 104, 240
	panel_frame(m, x, y, w, 150, tr("AB_TITLE", "Add bot", "Adicionar bot"))
	snd = 'play "sound/interface/button1.wav"'
	m.add(name="botname", type=T_OWNERDRAW, ownerdraw=239, style=ROW, r=(x + 14, y + 34, w - 28, 22), text=tr("AB_BOT", "Bot", "Bot"),
		  descText=tr("AB_BOT_D", "Click to pick the next bot; right click goes back.", "Clique para o próximo bot; botão direito volta."), action=[snd])
	m.add(name="botteam", type=T_OWNERDRAW, ownerdraw=241, style=ROW, r=(x + 14, y + 58, w - 28, 22), text=tr("AB_TEAM", "Team", "Equipe"),
		  cvarTest="g_gametype", disableCvar=["0", "1", "2", "3", "4", "5"], action=[snd])
	m.add(name="botskill", type=T_OWNERDRAW, ownerdraw=240, style=ROW, r=(x + 14, y + 82, w - 28, 22), text=tr("AB_SKILL", "Skill", "Nível"),
		  descText=tr("AB_SKILL_D", "The Resolve bots block with the timing of this level.", "Os bots do Resolve bloqueiam no tempo deste nível."), action=[snd])
	m.add(name="ok", type=T_BUTTON, style=PRIMARY, r=(x + 14, y + 114, w - 28, 24), text=tr("AB_ADD", "Add bot", "Adicionar bot"),
		  action=[snd, "uiScript addBot", "uiScript closeingame"])
	return m


def rows_at(m, x, y, w, items, rh=22, anchor=None):
	"""linhas de opção; itens com 'same' dividem a linha do anterior (as condições se excluem)"""
	for it in items:
		it = dict(it)
		if it.pop("same", False):
			y -= rh
		if it.get("kind") == "sec":
			m.add(style=SECTION, r=(x, y + 4, w, 14), text=it["text"], decoration=True, **({"rsAnchor": anchor} if anchor is not None else {}))
			y += rh
			continue
		it.pop("kind", None)
		it.setdefault("action", ['play "sound/interface/button1.wav"'])
		if anchor is not None:
			it.setdefault("rsAnchor", anchor)
		m.add(style=ROW, r=(x, y, w, rh - 2), **it)
		y += rh
	return y


def advanced_menu():
	m = Menu("advancedcreateserver", True, "Criar partida: avançado")
	m.onOpen = ["uiScript setui_dualforcepower"]
	esc = ['play "sound/interface/esc.wav"', "close advancedcreateserver", "open createserver"]
	m.onESC = esc
	background(m, False)
	title(m, tr("AD_TITLE", "Advanced", "Avançado"), tr("AD_BACK", "Create game", "Criar partida"), esc[1:])
	yes_no_lim = [(tr("AD_YES", "Yes", "Sim"), 0), (tr("AD_NO", "No", "Não"), 1), (tr("AD_LIMITED", "Limited", "Limitado"), 2)]
	gt = "ui_netGameType"
	col1 = [
		dict(kind="sec", text=tr("AD_COMBAT", "Combat", "Combate")),
		dict(name="normal", type=T_YESNO, cvar="g_friendlyfire", text=tr("AD_FF", "Friendly fire", "Fogo amigo"), cvarTest=gt, showCvar=["2", "3", "4", "5"]),
		dict(name="options", type=T_YESNO, cvar="g_weaponDisable", text=tr("AD_SABERONLY", "Lightsabers only", "Só sabres de luz"), cvarTest=gt, hideCvar=["1", "2", "4"]),
		dict(name="options", type=T_YESNO, cvar="g_duelWeaponDisable", text=tr("AD_SABERONLY", "Lightsabers only", "Só sabres de luz"), cvarTest=gt, showCvar=["1", "2"], same=True),
		dict(name="options", type=T_YESNO, cvar="g_privateDuel", text=tr("AD_CHALLENGE", "Allow saber challenge", "Permitir desafio de sabre"), cvarTest=gt, showCvar=["0", "3"]),
		dict(name="normal", type=T_OWNERDRAW, ownerdraw=286, text=tr("AD_MASTERY", "Force mastery", "Domínio da Força"), cvarTest=gt, hideCvar=["4"]),
		dict(name="options", type=T_YESNO, cvar="g_forcePowerDisable", text=tr("AD_NOFORCE", "Disable the Force", "Desligar a Força"), cvarTest=gt, hideCvar=["1", "2", "4"],
			 action=["uiScript forcePowersDisable", 'play "sound/interface/button1.wav"']),
		dict(name="options", type=T_MULTI, cvar="g_forcePowerDisable", text=tr("AD_POWERS", "Force powers", "Poderes da Força"), cvarFloatList=yes_no_lim,
			 cvarTest=gt, showCvar=["1", "2"], same=True, action=["uiScript dualForcePowers", 'play "sound/interface/button1.wav"']),
		dict(name="expert", type=T_YESNO, cvar="g_saberLocking", text=tr("AD_LOCKS", "Saber locks", "Travamento de sabres")),
		dict(kind="sec", text=tr("AD_RULES", "Game rules", "Regras do jogo")),
		dict(name="expert", type=T_YESNO, cvar="g_teamautojoin", text=tr("AD_AUTOJOIN", "Auto join a team", "Entrar numa equipe sozinho")),
		dict(name="options", type=T_YESNO, cvar="g_forceBasedTeams", text=tr("AD_SIDETEAMS", "Light and dark teams", "Equipes da Luz e do Lado Sombrio"), cvarTest=gt, showCvar=["3", "5"]),
	]
	col2 = [
		dict(kind="sec", text=tr("AD_SERVER", "Server", "Servidor")),
		dict(name="auto_map_cycle", type=T_YESNO, cvar="g_autoMapCycle", text=tr("AD_CYCLE", "Change map automatically", "Trocar de mapa sozinho")),
		dict(name="expert", type=T_YESNO, cvar="g_allowvote", text=tr("AD_VOTING", "Allow votes", "Permitir votações")),
		dict(name="normal", type=T_MULTI, cvar="ui_dedicated", text=tr("AD_DEDICATED", "Dedicated server", "Servidor dedicado"),
			 cvarFloatList=[(tr("AD_NO", "No", "Não"), 0), (tr("AD_LAN", "Local network", "Rede local"), 1), (tr("AD_INTERNET", "Internet", "Internet"), 2)]),
		dict(name="expert", type=T_EDIT, cvar="g_password", maxChars=24, text=tr("AD_PASSWORD", "Password", "Senha")),
		dict(kind="sec", text=tr("AD_CONNECTION", "Connection", "Conexão")),
		dict(name="normal", type=T_YESNO, cvar="sv_pure", text=tr("AD_PURE", "Pure server", "Servidor puro")),
		dict(name="expert", type=T_YESNO, cvar="sv_allowdownload", text=tr("AD_DOWNLOAD", "Allow downloads", "Permitir downloads")),
		dict(name="expert", type=9, cvar="sv_minping", maxChars=4, text=tr("AD_MINPING", "Minimum ping", "Ping mínimo")),
		dict(name="expert", type=9, cvar="sv_maxping", maxChars=4, text=tr("AD_MAXPING", "Maximum ping", "Ping máximo")),
		dict(name="expert", type=9, cvar="sv_maxrate", maxChars=6, text=tr("AD_MAXRATE", "Maximum rate", "Taxa máxima")),
		dict(name="expert", type=9, cvar="sv_reconnectlimit", maxChars=3, text=tr("AD_RECONNECT", "Reconnect limit (s)", "Espera para reconectar (s)")),
	]
	rows_at(m, 40, 66, 360, col1)
	rows_at(m, 454, 66, 360, col2, anchor=RIGHT)
	m.add(name="done", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("CH_DONE", "Done", "Pronto"),
		  action=[SND] + esc[1:])
	hints(m, tr("HINTS_CREATE", "Enter:change|Esc:back", "Enter:mudar|Esc:voltar"))
	return m


def quick_menu():
	"""Jogo rápido: modo, mapa e bots numa tela só (no lugar de quickgame, quickgame2 e quickbots)"""
	m = Menu("quickgame", True, "Jogo rapido")
	m.onOpen = ["uiScript loadArenas", "uiScript checkforsiege"]
	esc = ['play "sound/interface/esc.wav"', "close quickgame", "open main"]
	m.onESC = esc
	background(m, False)
	title(m, tr("QG_TITLE", "Quick game", "Jogo rápido"), "@RS_BACK", esc[1:])
	snd = 'play "sound/interface/button1.wav"'
	gt = "ui_netGameType"
	x, w = 40, 250
	m.add(name="sec_game", style=SECTION, r=(x, 62, w, 14), text=tr("CG_GAME", "Game", "Partida"), decoration=True)
	rows_at(m, x, 80, w, [
		dict(name="solo_gametypefield", type=T_OWNERDRAW, ownerdraw=245, text=tr("CG_MODE", "Mode", "Modo"), action=[snd, "uiScript checkforsiege"]),
		dict(name="options", type=T_YESNO, cvar="g_weaponDisable", text=tr("AD_SABERONLY", "Lightsabers only", "Só sabres de luz"), cvarTest=gt, hideCvar=["1", "2"]),
		dict(name="options", type=T_YESNO, cvar="g_duelWeaponDisable", text=tr("AD_SABERONLY", "Lightsabers only", "Só sabres de luz"), cvarTest=gt, showCvar=["1", "2"], same=True),
		dict(name="options", type=T_YESNO, cvar="g_forcePowerDisable", text=tr("AD_NOFORCE", "Disable the Force", "Desligar a Força"), cvarTest=gt, hideCvar=["4"],
			 action=["uiScript forcePowersDisable", snd]),
		dict(name="normal", type=T_OWNERDRAW, ownerdraw=286, text=tr("AD_MASTERY", "Force mastery", "Domínio da Força"), cvarTest=gt, hideCvar=["4"]),
		dict(name="normal", type=9, cvar="timelimit", maxChars=4, text=tr("CG_TIME", "Time limit (min)", "Tempo (min)")),
		dict(name="normal", type=9, cvar="fraglimit", maxChars=4, text=tr("CG_KILLS", "Kill limit", "Limite de abates"), cvarTest=gt, showCvar=["0", "3"]),
		dict(name="normal", type=9, cvar="capturelimit", maxChars=4, text=tr("CG_CAPS", "Capture limit", "Limite de capturas"), cvarTest=gt, showCvar=["5"], same=True),
		dict(name="normal", type=9, cvar="duel_fraglimit", maxChars=4, text=tr("CG_DUELS", "Duel wins", "Vitórias no duelo"), cvarTest=gt, hideCvar=["0", "3", "4", "5"], same=True),
		dict(name="expert_button", type=9, cvar="bot_minplayers", maxChars=3, text=tr("CG_MINPLAYERS", "Fill with bots up to", "Completar com bots até")),
		dict(name="expert_button", type=9, cvar="sv_maxclients", maxChars=3, text=tr("CG_MAXPLAYERS", "Maximum players", "Jogadores no máximo")),
		dict(name="difficulty_button", type=T_OWNERDRAW, ownerdraw=207, text=tr("CG_SKILL", "Bot skill", "Nível dos bots")),
	], rh=24)
	x2, w2 = 306, 270
	m.add(name="sec_map", style=SECTION, r=(x2, 62, w2, 14), text=tr("CG_MAP", "Map", "Mapa"), decoration=True)
	m.add(name="maplist", type=T_LISTBOX, style=LIST, r=(x2, 82, w2, 186), rsAnchor=STRETCH, feeder=4, elementwidth=120,
		  elementheight=18, elementtype=0, columns="1 2 196 172", action=[snd])
	m.add(name="mapcard", style=MAPCARD, r=(x2, 276, w2, 134), rsAnchor=STRETCH, decoration=True)
	x3, w3 = 594, 220
	m.add(name="sec_slots", style=SECTION, r=(x3, 62, w3, 14), rsAnchor=RIGHT, text=tr("CG_SLOTS", "Players", "Jogadores"), decoration=True)
	ods = [210, 215, 211, 216, 212, 217, 213, 218, 214, 219, 280, 283, 281, 284, 282, 285]
	for i, od in enumerate(ods):
		m.add(name="botlist_slot", type=T_OWNERDRAW, ownerdraw=od, style=ROW, r=(x3, 82 + i * 20, w3, 19), rsAnchor=RIGHT, text="%d" % (i + 1),
			  descText=tr("CG_SLOT_D", "Click to switch between human, a bot or closed.", "Clique para trocar entre humano, um bot ou fechada."),
			  action=[snd])
	m.add(name="accept", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT, text=tr("QG_START", "Play", "Jogar"),
		  action=[snd, "uiScript weaponDisable", 'setcvar ui_singlePlayerActive "1"', "uiScript StartServer", "close quickgame"])
	hints(m, tr("HINTS_CREATE", "Enter:change|Esc:back", "Enter:mudar|Esc:voltar"))
	return m


def force_menu():
	"""Força (dentro do jogo): posto, lado, modelos salvos e o posto de cada poder; nomes e grupos do original"""
	N = CHAR_GAME
	m = Menu(N["force"], False, "Força (dentro do jogo)")
	m.onOpen = ['uiScript setForce "none"']
	m.onClose = ['uiScript setForce "none"']
	esc = ['play "sound/interface/esc.wav"', "close " + N["force"], "open " + N["model"]]
	m.onESC = esc
	background(m, True)
	title(m, tr("CH_TITLE", "Character", "Personagem"), "@RS_BACK", esc[1:])
	char_tabs(m, N["force"], N)
	snd = 'play "sound/interface/button1.wav"'
	x, w = 40, 250
	y = rows_at(m, x, 90, w, [
		dict(kind="sec", text=tr("FC_RANK_SEC", "Mastery", "Domínio")),
		dict(name="rankdisplay", type=T_OWNERDRAW, ownerdraw=258, text=tr("FC_RANK", "Rank", "Posto"), decoration=True),
		dict(name="setpoints", type=T_OWNERDRAW, ownerdraw=288, text=tr("FC_POINTS", "Points left", "Pontos livres"), decoration=True),
		dict(name="setside", group="playersettingforcegroup", type=T_OWNERDRAW, ownerdraw=257, text=tr("FC_SIDE", "Side", "Lado"),
			 descText=tr("FC_SIDE_D", "Light or dark side: each one opens its own powers.", "Lado da Luz ou Sombrio: cada um abre os seus poderes."), action=[snd]),
		dict(kind="sec", text=tr("FC_TEMPLATES", "Saved setups", "Montagens salvas")),
	])
	m.add(name="fcflist", type=T_LISTBOX, style=LIST, r=(x, y, w, 110), feeder=0x10, elementwidth=155, elementheight=18, elementtype=0,
		  columns="1 2 240 250", descText=tr("FC_TEMPLATES_D", "Load a saved setup of powers.", "Carrega uma montagem de poderes salva."), action=[snd])
	y += 116
	m.add(name="namefield", type=T_EDIT, style=ROW, r=(x, y, w, 20), cvar="ui_SaveFCF", maxChars=24, text=tr("FC_FILE", "Name", "Nome"), action=[snd])
	m.add(name="templatesave", group="playerforcetemplatesave", type=T_BUTTON, style=GHOST, r=(x, y + 26, 120, 22),
		  text=tr("FC_SAVE", "Save setup", "Salvar montagem"), action=[snd, "uiScript saveTemplate"])
	# poderes: clique sobe um posto, botão direito desce (UI_ForcePowerRank_HandleKey)
	x2, w2 = 320, 300
	core = [("setfp_jump", 260, tr("FP_JUMP", "Jump", "Pulo")), ("setfp_push", 262, tr("FP_PUSH", "Push", "Empurrão")),
			("setfp_pull", 263, tr("FP_PULL", "Pull", "Puxão")), ("setfp_speed", 261, tr("FP_SPEED", "Speed", "Velocidade")),
			("setfp_see", 273, tr("FP_SEE", "Sense", "Percepção"))]
	light = [("setfp_absorb", 269, tr("FP_ABSORB", "Absorb", "Absorver")), ("setfp_healself", 259, tr("FP_HEAL", "Heal", "Cura")),
			 ("setfp_protect", 268, tr("FP_PROTECT", "Protect", "Proteção")), ("setfp_mindtrick", 264, tr("FP_TRICK", "Mind trick", "Truque mental"))]
	dark = [("setfp_grip", 265, tr("FP_GRIP", "Grip", "Estrangular")), ("setfp_drain", 272, tr("FP_DRAIN", "Drain", "Drenar")),
			("setfp_lightning", 266, tr("FP_LIGHTNING", "Lightning", "Relâmpago")), ("setfp_rage", 267, tr("FP_RAGE", "Rage", "Fúria"))]
	saber = [("setfp_saberattack", 274, tr("FP_SABERATK", "Saber offense", "Ataque de sabre")),
			 ("setfp_saberdefend", 275, tr("FP_SABERDEF", "Saber defense", "Defesa de sabre")),
			 ("setfp_saberthrow", 276, tr("FP_SABERTHROW", "Saber throw", "Arremesso de sabre"))]
	rh = 20

	def power(name, od, label, yy, group, **kw):
		m.add(name=name, group=group, type=T_OWNERDRAW, ownerdraw=od, style=ROW, r=(x2, yy, w2, rh - 2), text=label, action=[snd], **kw)

	y = 90
	m.add(style=SECTION, r=(x2, y + 4, w2, 14), text=tr("FC_CORE", "Core powers", "Poderes básicos"), decoration=True)
	y += rh
	for nm, od, lb in core:
		power(nm, od, lb, y, "playersettingforcegroup")
		y += rh
	# Luz e Lado Sombrio dividem o lugar: o jogo mostra um grupo ou o outro conforme o lado
	m.add(name="sec_light", group="lightpowers", style=SECTION, r=(x2, y + 4, w2, 14), text=tr("FC_LIGHT", "Light side", "Lado da Luz"), decoration=True)
	m.add(name="sec_dark", group="darkpowers", style=SECTION, r=(x2, y + 4, w2, 14), text=tr("FC_DARK", "Dark side", "Lado Sombrio"),
		  decoration=True, rsColor=RED)
	y += rh
	for i, ((ln, lo, ll), (dn, do, dl)) in enumerate(zip(light, dark)):
		power(ln, lo, ll, y, "lightpowers")
		power(dn, do, dl, y, "darkpowers")
		y += rh
	power("setfp_teamheal", 270, tr("FP_TEAMHEAL", "Team heal", "Cura em equipe"), y, "lightpowers_team",
		  cvarTest="ui_about_gametype", hideCvar=["0", "1", "2", "3", "4"])
	power("setfp_powerother", 271, tr("FP_TEAMFORCE", "Team energize", "Energizar equipe"), y, "darkpowers_team",
		  cvarTest="ui_about_gametype", hideCvar=["0", "1", "2", "3", "4"])
	y += rh
	m.add(style=SECTION, r=(x2, y + 4, w2, 14), text=tr("FC_SABER", "Lightsaber", "Sabre de luz"), decoration=True)
	y += rh
	for nm, od, lb in saber:
		power(nm, od, lb, y, "playersettingforcegroup")
		y += rh
	side_note(m, 640, 90, 174, tr("CH_NOTE", "Tip", "Dica"),
			  tr("FC_NOTE_D", "Click a power to raise it, right click to lower it. Powers of the other side and those off on the server stay dim.",
				 "Clique num poder para subir, botão direito para descer. Os do outro lado e os desligados no servidor ficam apagados."), h=110)
	m.add(name="applyjoin", group="playerforcejoin", type=T_BUTTON, style=PRIMARY, r=(674, 410, 140, 26), rsAnchor=RIGHT,
		  text=tr("CH_DONE", "Done", "Pronto"),
		  descText=tr("FC_DONE_D", "Keep these powers and go back to Model to apply.", "Guarda estes poderes e volta para Modelo para aplicar."),
		  action=[snd, 'uiScript setForce "same"', "close " + N["force"], "open " + N["model"]])
	hints(m, tr("HINTS_FORCE", "Click:raise|Right click:lower|Esc:back", "Clique:subir|Botão direito:descer|Esc:voltar"))
	return m


def popup_frame(m, w, h, title_t):
	"""janela por cima da tela de servidores: véu, painel no centro e título"""
	m.props.append("popup")
	background(m, True)
	x, y = 427 - w / 2, 240 - h / 2
	m.add(name="panel", style=PANEL, r=(x, y, w, h), rsAnchor=CENTER, decoration=True)
	m.add(name="ptitle", style=TEXT, r=(x + 20, y + 14, w - 40, 22), rsAnchor=CENTER, text=title_t, font=F_DISPB, textscale=1.4,
		  forecolor="0.949 0.965 0.98 1", decoration=True)
	return x + 20, y + 46, w - 40


def popup_buttons(m, x, y, w, buttons):
	bx = x + w
	for i, (name, lab, style, cmds) in enumerate(reversed(buttons)):
		bw = 104
		bx -= bw
		m.add(name=name, type=T_BUTTON, style=style, r=(bx, y, bw, 22), rsAnchor=CENTER, text=lab, action=[SND] + cmds)
		bx -= 8


def popup_menus():
	out = []
	# senha (escolhida antes de entrar) e senha pedida pelo servidor
	for name, join in (("password_popmenu", False), ("password_request", True)):
		m = Menu(name, False, "Senha do servidor")
		m.onESC = ['play "sound/interface/esc.wav"', "close " + name]
		x, y, w = popup_frame(m, 300, 132, tr("PW_TITLE", "Server password", "Senha do servidor"))
		m.add(name="passwordEntry", type=T_EDIT, style=ROW, r=(x, y, w, 22), rsAnchor=CENTER, cvar="password", maxChars=24,
			  text=tr("PW_FIELD", "Password", "Senha"), action=[SND])
		if join:
			popup_buttons(m, x, y + 40, w, [("cancel", tr("PW_CANCEL", "Cancel", "Cancelar"), GHOST, ["close " + name]),
											 ("doneText", tr("PW_JOIN", "Join", "Entrar"), PRIMARY, ["uiscript JoinServer", "close " + name])])
		else:
			popup_buttons(m, x, y + 40, w, [("doneText", tr("CH_DONE", "Done", "Pronto"), PRIMARY, ["close " + name])])
		out.append(m)
	# favorito novo
	m = Menu("createfavorite_popmenu", False, "Novo favorito")
	m.onOpen = ["setfocus addressEntry"]
	m.onESC = ['play "sound/interface/esc.wav"', "close createfavorite_popmenu"]
	x, y, w = popup_frame(m, 320, 156, tr("FV_TITLE", "New favorite", "Novo favorito"))
	m.add(name="addressEntry", type=T_EDIT, style=ROW, r=(x, y, w, 22), rsAnchor=CENTER, cvar="ui_favoriteAddress", maxChars=48,
		  text=tr("FV_ADDRESS", "Address (IP:port)", "Endereço (IP:porta)"), action=[SND])
	m.add(name="nameEntry", type=T_EDIT, style=ROW, r=(x, y + 26, w, 22), rsAnchor=CENTER, cvar="ui_favoriteName", maxChars=32,
		  text=tr("FV_NAME", "Name", "Nome"), action=[SND])
	popup_buttons(m, x, y + 62, w, [("cancel", tr("PW_CANCEL", "Cancel", "Cancelar"), GHOST, ["close createfavorite_popmenu"]),
									 ("doneText", tr("FV_ADD", "Add", "Adicionar"), PRIMARY, ["uiScript CreateFavorite", "close createfavorite_popmenu"])])
	out.append(m)
	# informações do servidor
	m = Menu("serverinfo_popmenu", False, "Informacoes do servidor")
	m.onOpen = ["uiScript ServerStatus"]
	m.onESC = ['play "sound/interface/esc.wav"', "close serverinfo_popmenu"]
	x, y, w = popup_frame(m, 420, 330, tr("SI_TITLE", "Server information", "Informações do servidor"))
	m.add(name="serverinfoList", type=T_LISTBOX, style=LIST, r=(x, y, w, 236), rsAnchor=CENTER, feeder=0x0d, elementwidth=120,
		  elementheight=16, elementtype=0, columns="4 2 40 20  46 120 40  170 120 40  296 80 20", raw=["notselectable"])
	popup_buttons(m, x, y + 246, w, [("refresh", tr("SI_REFRESH", "Refresh", "Atualizar"), GHOST, ["uiScript ServerStatus"]),
									  ("doneText", tr("CH_DONE", "Done", "Pronto"), PRIMARY, ["close serverinfo_popmenu"])])
	out.append(m)
	# achar jogador
	m = Menu("findplayer_popmenu", False, "Achar jogador")
	m.onOpen = ["uiScript FindPlayer", "setfocus nameEntry"]
	m.onESC = ['play "sound/interface/esc.wav"', "close findplayer_popmenu"]
	x, y, w = popup_frame(m, 440, 352, tr("FP2_TITLE", "Find player", "Achar jogador"))
	m.add(name="nameEntry", type=T_EDIT, style=ROW, r=(x, y, w, 22), rsAnchor=CENTER, cvar="ui_findplayer", maxChars=32,
		  text=tr("FP2_NAME", "Player name", "Nome do jogador"), action=["uiScript FindPlayer"])
	m.add(name="serverNameList", type=T_LISTBOX, style=LIST, r=(x, y + 28, w, 82), rsAnchor=CENTER, feeder=0x0e, elementwidth=120,
		  elementheight=16, elementtype=0, columns="1 2 390 60", action=[SND])
	m.add(name="serversFoundMsg", style=TEXT, r=(x, y + 114, w, 16), rsAnchor=CENTER, cvar="ui_playerServersFound", font=F_TEXT,
		  textscale=0.62, forecolor="0.949 0.965 0.98 0.6", decoration=True)
	m.add(name="serverInfoList", type=T_LISTBOX, style=LIST, r=(x, y + 134, w, 118), rsAnchor=CENTER, feeder=0x0d, elementwidth=120,
		  elementheight=16, elementtype=0, columns="4 2 40 20  46 120 40  170 120 40  296 80 20", raw=["notselectable"])
	popup_buttons(m, x, y + 262, w, [("search", tr("FP2_SEARCH", "Search", "Procurar"), GHOST, ["uiScript FindPlayer"]),
									  ("doneText", tr("CH_DONE", "Done", "Pronto"), GHOST, ["close findplayer_popmenu"]),
									  ("join", tr("PW_JOIN", "Join", "Entrar"), PRIMARY, ["uiScript FoundPlayerJoinServer"])])
	out.append(m)
	# erro (ao cair de um servidor, por exemplo)
	m = Menu("error_popmenu", False, "Erro")
	m.onClose = ["uiScript clearError"]
	m.onESC = ["close error_popmenu", "open main"]
	x, y, w = popup_frame(m, 400, 200, tr("ER_TITLE", "Something went wrong", "Algo deu errado"))
	m.add(name="errorinfo", type=T_TEXT, style=TEXT, r=(x, y + 4, w, 90), rsAnchor=CENTER, cvar="com_errorMessage", font=F_TEXT, textscale=0.7,
		  forecolor="1 0.69 0.125 1", decoration=True, autowrapped=True)
	popup_buttons(m, x, y + 112, w, [("exit", tr("ER_OK", "OK", "OK"), PRIMARY, ['play "sound/misc/nomenu.wav"', "close error_popmenu", "open main"])])
	out.append(m)
	return out

# placar (TAB) do cgame: cg_resolve_load.c lê as chaves RS_SC_*
tr("SC_NAME", "PLAYER", "JOGADOR")
tr("SC_SCORE", "SCORE", "PONTOS")
tr("SC_WL", "W / L", "V / D")
tr("SC_PING", "PING", "PING")
tr("SC_TIME", "MIN", "MIN")
tr("SC_READY", "Ready", "Pronto")
tr("SC_BOT", "BOT", "BOT")
tr("SC_PLAYERS", "Players", "Jogadores")
tr("SC_SPECTATORS", "Spectators", "Espectadores")
tr("SC_RED", "Red team", "Equipe vermelha")
tr("SC_BLUE", "Blue team", "Equipe azul")
tr("SC_REDLEADS", "Red team leads", "A equipe vermelha lidera")
tr("SC_BLUELEADS", "Blue team leads", "A equipe azul lidera")
tr("SC_TIED", "Tied at %i", "Empate em %i")
tr("SC_PLACE", "#%i of %i  \u00b7  %i points", "#%i de %i  \u00b7  %i pontos")	# a fonte de títulos não tem o º
tr("SC_DUELWIN", "%s^7 wins the duel", "%s^7 venceu o duelo")
tr("SC_VERSUS", "vs", "contra")
tr("SC_KILLEDBY", "Defeated by", "Derrotado por")
tr("SC_SIEGE1", "Team 1 wins", "A equipe 1 venceu")
tr("SC_SIEGE2", "Team 2 wins", "A equipe 2 venceu")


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
MAIN_CLASSIC = ["connect", "rules", "rules_games", "rules_force", "rules_weapons", "rules_items", "rules_moves",
				"vid_warning", "videodriver"]
INGAME_CLASSIC = ["connect", "ingame_about", "ingame_siegeobjectives",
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
	lst("menus.txt", ["main", "servers", "popups", "create", "character", "demos", "settings", "resolve", "quit"], MAIN_CLASSIC, "Menus do menu principal (ui_rsTheme 1).")
	lst("ingame.txt", ["ingame", "ingame_team", "ingame_char", "ingame_settings", "resolve", "leave"], INGAME_CLASSIC, "Menus dentro do jogo (ui_rsTheme 1).")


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
	write_menu("ingame.menu", [ingame_menu(), camera_menu()], assets=True)
	write_menu("ingame_settings.menu", [settings_menu("ingame_setup", True, "video"), settings_menu("ingame_controls", True, "keys")])
	write_menu("resolve.menu", [resolve_menu()])
	write_menu("servers.menu", [servers_menu()])
	write_menu("create.menu", [create_menu(), advanced_menu(), quick_menu()])
	write_menu("popups.menu", popup_menus())
	write_menu("character.menu", [player_menu(), player2_menu(), saber_menu(), profile_menu()])
	write_menu("ingame_char.menu", [player_menu(CHAR_GAME), player2_menu(CHAR_GAME), saber_menu(CHAR_GAME), force_menu(), profile_menu(CHAR_GAME)])
	write_menu("demos.menu", [demos_menu()])
	write_menu("ingame_team.menu", [team_menu(), vote_menu(), callvote_menu(), addbot_menu()])
	write_menu("quit.menu", [quit_menu()])
	write_menu("leave.menu", [leave_menu()])
	write_lists()
	write_strings()
	print("menus e %d textos gerados em %s" % (len(S), OUT))


if __name__ == "__main__":
	main()
