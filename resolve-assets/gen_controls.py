#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: gera ui/jamp/controls.menu e ui/jamp/ingame_controls.menu com a aba
"RESOLVE" no menu de teclas.

Parte dos menus originais do jogo (resolve-assets/orig/ui/jamp, vindos do
código-fonte que a Raven liberou em GPL) e faz só três mudanças em cada um:
  1. um 8º botão de aba, "RESOLVE", logo abaixo de "OTHER";
  2. cada aba existente passa a esconder a aba do Resolve (e a apagar o botão dela);
  3. as linhas de tecla da aba do Resolve, copiadas do modelo de linha do próprio menu.

Uso: python3 resolve-assets/gen_controls.py
Saída: resolve-assets/pk3/ui/jamp/controls.menu e ingame_controls.menu (CRLF, ASCII).
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ORIG = os.path.join(HERE, "orig", "ui", "jamp")
OUT = os.path.join(HERE, "pk3", "ui", "jamp")

GROUP = "resolvecontrols"
BUTTON = "resolvecontrolbutton"

# linhas da aba: (texto, comando, descrição). Texto em ASCII: as fontes do jogo
# não têm todos os acentos.
BINDS = [
	("Bloquear / mirar:", "+rs_block",
	 "Sabre: segure para defender. Arma de fogo: segure para mirar."),
	("Ataque alternativo:", "+altattack",
	 "Arremessa o sabre, ate o bastao. Arma na mira: tiro especial. Sem mirar: chute."),
	("Sabre e finta:", "weapon 1",
	 "Liga e desliga. Segurar: guarda. Na preparacao do golpe: finta."),
	("Estilo de luta:", "saberAttackCycle",
	 "Troca o estilo de luta do sabre."),
	("Gancho:", "+rs_grapple",
	 "Segure para se puxar ate onde esta mirando. Fora de combate."),
	("Chute (sugestao: X):", "+rs_kick",
	 "Em todos os estilos. Depois do seu perfeito, derruba. 5 s de espera."),
	("Menu do Resolve:", "rs_menu",
	 "Abre o menu de opcoes do Resolve."),
	("Photo mode:", "rs_photo",
	 "Fotos e videos curtos sem a interface, com a camera livre."),
]
DEFAULT_TEXT = "Usar teclas recomendadas"
DEFAULT_DESC = "Bloqueio no botao direito, ataque alternativo na rodinha, menu no F7, Photo mode no F8."


def find_item(text, name):
	"""Devolve (início, fim) do bloco itemDef que tem 'name <name>'."""
	m = re.search(r"^\s*name\s+\"?%s\"?\s*$" % re.escape(name), text, re.M | re.I)
	if not m:
		sys.exit("item %s não encontrado" % name)
	start = text.rfind("itemDef", 0, m.start())
	open_brace = text.index("{", start)
	depth, i = 0, open_brace
	while True:
		c = text[i]
		if c == "{":
			depth += 1
		elif c == "}":
			depth -= 1
			if depth == 0:
				break
		i += 1
	line_start = text.rfind("\n", 0, start) + 1
	return line_start, i + 1


def set_key(block, key, value):
	"""Troca o valor de uma palavra-chave de linha única no bloco."""
	new, n = re.subn(r"^(\s*%s\s+).*$" % key, lambda m: m.group(1) + value, block, count=1, flags=re.M | re.I)
	if n != 1:
		sys.exit("palavra-chave %s não encontrada" % key)
	return new


def get_key(block, key):
	m = re.search(r"^\s*%s\s+(.*?)\s*$" % key, block, re.M | re.I)
	return m.group(1) if m else None


def rect_shift(rect, dy):
	x, y, w, h = [float(v) for v in rect.split()]
	return "%g %g %g %g" % (x, y + dy, w, h)


def tab_lines(text, idle_color):
	"""Acrescenta a aba do Resolve às listas de 'hide/show' e 'setitemcolor' das abas existentes."""
	out = []
	for line in text.split("\n"):
		out.append(line)
		indent = re.match(r"\s*", line).group(0)
		if re.match(r"\s*(show|hide)\s+othercontrols\s*;?\s*$", line, re.I):
			out.append("%shide\t\t\t%s ;\t// RESOLVE" % (indent, GROUP))
		elif re.match(r"\s*setitemcolor\s+othercontrolbutton\s", line, re.I):
			out.append("%ssetitemcolor\t\t%s\t\tforecolor %s ;\t// RESOLVE" % (indent, BUTTON, idle_color))
	return "\n".join(out)


def build(fname):
	path = os.path.join(ORIG, fname)
	text = open(path, "rb").read().decode("latin-1").replace("\r\n", "\n")

	# cor de aba apagada e de aba escolhida, lidas do próprio menu
	m = re.search(r"setitemcolor\s+othercontrolbutton\s+forecolor\s+([0-9. ]+?)\s*;", text, re.I)
	idle = m.group(1).strip()

	# modelos (antes de mexer no texto)
	gs, ge = find_item(text, "othercontrolbutton_glow")
	glow_tpl = text[gs:ge]
	bs, be = find_item(text, "othercontrolbutton")
	button_tpl = text[bs:be]
	ls, le = find_item(text, "movement1")
	line_tpl = text[ls:le]
	ols, ole = find_item(text, "other1")
	other1 = text[ols:ole]

	text = tab_lines(text, idle)

	# 1. botão de aba
	step = float(get_key(button_tpl, "rect").split()[1]) - \
		float(get_key(text[find_item(text, "mousejoystickcontrolbutton")[0]:], "rect").split()[1])
	glow = set_key(glow_tpl, "name", BUTTON + "_glow")
	glow = set_key(glow, "rect", rect_shift(get_key(glow_tpl, "rect"), step))
	btn = set_key(button_tpl, "name", BUTTON)
	btn = set_key(btn, "text", "RESOLVE")
	btn = set_key(btn, "rect", rect_shift(get_key(button_tpl, "rect"), step))
	btn = set_key(btn, "descText", "\"Teclas do sistema de combate Resolve.\"")
	btn = btn.replace("othercontrolbutton_glow", BUTTON + "_glow")
	# ação: mostra só o grupo do Resolve e acende só este botão
	act_s = btn.lower().index("action")
	act_o = btn.index("{", act_s)
	act_e = btn.index("}", act_o)
	indent = "\t\t\t\t"
	act = ["", indent + "play\t\t\t\"sound/interface/button1.wav\" ;",
		   indent + "show\t\t\tsetup_background ;"]
	for g in ("movecontrols", "attackcontrols", "weaponcontrols", "forcecontrols", "forcecontrols2", "joycontrols", "othercontrols"):
		act.append(indent + "hide\t\t\t%s ;" % g)
	if "quickcontrols" in text:
		act.append(indent + "hide\t\t\tquickcontrols ;")
	act.append(indent + "show\t\t\t%s ;" % GROUP)
	for b in ("movementcontrolbutton", "attackcontrolbutton", "weaponscontrolbutton", "forcecontrolbutton",
			  "forcecontrolbutton2", "mousejoystickcontrolbutton", "othercontrolbutton"):
		act.append(indent + "setitemcolor\t\t%s\t\tforecolor %s ;" % (b, idle))
	act.append(indent + "setitemcolor\t\t%s\t\tforecolor 1 1 1 1 ;" % BUTTON)
	btn = btn[:act_o + 1] + "\n".join(act) + "\n\t\t\t" + btn[act_e:]

	_, be2 = find_item(text, "othercontrolbutton")
	text = text[:be2] + "\n\n\t\t// RESOLVE: aba do Resolve\n\t\t" + glow.lstrip() + "\n\n\t\t" + btn.lstrip() + text[be2:]

	# 2. linhas de tecla, no lugar das linhas da aba OTHER
	r0 = get_key(other1, "rect").split()
	x, y0, w, h = float(r0[0]), float(r0[1]), float(r0[2]), float(r0[3])
	hl0 = int(re.search(r"show\s+highlight(\d+)", other1, re.I).group(1))
	items = []
	for i, (label, cmd, desc) in enumerate(BINDS):
		it = set_key(line_tpl, "name", "rs_bind%d" % (i + 1))
		it = set_key(it, "group", GROUP)
		it = set_key(it, "text", "\"%s\"" % label)
		it = set_key(it, "cvar", "\"%s\"" % cmd)
		it = set_key(it, "rect", "%g %g %g %g" % (x, y0 + i * h, w, h))
		it = set_key(it, "descText", "\"%s\"" % desc)
		it = re.sub(r"highlight\d+", "highlight%d" % (hl0 + i), it)
		items.append(it.lstrip())
	# botão de teclas recomendadas: mesma linha de texto, sem tecla
	i = len(BINDS) + 1
	btn2 = set_key(line_tpl, "name", "rs_defaultkeys")
	btn2 = set_key(btn2, "group", GROUP)
	btn2 = set_key(btn2, "type", "ITEM_TYPE_BUTTON")
	btn2 = set_key(btn2, "text", "\"%s\"" % DEFAULT_TEXT)
	btn2 = re.sub(r"^\s*cvar\s+.*\n", "", btn2, flags=re.M)
	btn2 = set_key(btn2, "rect", "%g %g %g %g" % (x, y0 + i * h, w, h))
	btn2 = set_key(btn2, "textalign", "ITEM_ALIGN_CENTER")
	btn2 = set_key(btn2, "textalignx", "%g" % (w / 2))
	btn2 = set_key(btn2, "descText", "\"%s\"" % DEFAULT_DESC)
	btn2 = re.sub(r"highlight\d+", "highlight%d" % (hl0 + i), btn2)
	btn2 = re.sub(r"^[ \t]*(show|hide)\s+keybindstatus[^\n]*\n", "", btn2, flags=re.I | re.M)
	btn2 = re.sub(r"(play\s+\"sound/interface/button1.wav\"\s*;?)", r"\1\n\t\t\t\tuiScript\t\trs_defaultKeys ;", btn2, count=1)
	items.append(btn2.lstrip())

	block = "\n//----------------------------------------------------------------------------------------------\n" \
		"//\n//\tRESOLVE (aba gerada por resolve-assets/gen_controls.py)\n//\n" \
		"//----------------------------------------------------------------------------------------------\n\t\t" + \
		"\n\n\t\t".join(items) + "\n\n"
	# antes do bloco da aba OTHER
	ols2, _ = find_item(text, "other1")
	marker = text.rfind("//---", 0, ols2)
	marker = text.rfind("\n", 0, text.rfind("//---", 0, marker)) + 1
	text = text[:marker] + block + text[marker:]

	header = "// RESOLVE: arquivo gerado por resolve-assets/gen_controls.py a partir do menu original.\n"
	text = header + text
	text.encode("ascii")
	os.makedirs(OUT, exist_ok=True)
	with open(os.path.join(OUT, fname), "wb") as f:
		f.write(text.replace("\n", "\r\n").encode("ascii"))
	print("gerado", fname)


if __name__ == "__main__":
	for f in ("controls.menu", "ingame_controls.menu"):
		build(f)
