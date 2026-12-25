"""
RESOLVE - confere os menus de teclas gerados (aba RESOLVE) sem abrir o jogo:
  - o gerado só ACRESCENTA linhas ao menu original (nenhuma linha some ou muda);
  - chaves balanceadas e só ASCII;
  - cada linha de tecla da aba usa um comando da lista de controles do jogo (g_bindCommands);
  - todo uiScript usado existe em ui_main.c;
  - todo highlight citado existe no menu;
  - todas as abas escondem a aba do Resolve e a aba do Resolve esconde as outras;
  - o botão da aba cabe no retângulo do menu.
Uso: python3 controls_check.py <raiz do OpenJK>
"""
import difflib
import os
import re
import sys

root = sys.argv[1]
ui_shared = open(os.path.join(root, "codemp", "ui", "ui_shared.c"), encoding="utf-8", errors="replace").read()
ui_main = open(os.path.join(root, "codemp", "ui", "ui_main.c"), encoding="utf-8", errors="replace").read()
binds = set(re.findall(r'^\s*"([^"]+)",', re.search(r"g_bindCommands\[\]\s*=\s*\{(.*?)\};", ui_shared, re.S).group(1), re.M))
uiscripts = {k.lower() for k in re.findall(r'Q_stricmp\(name, "([A-Za-z0-9_]+)"\)', ui_main)}

fails = []
checks = 0


def check(cond, msg):
	global checks
	checks += 1
	if not cond:
		fails.append(msg)


TABS = ["movecontrols", "attackcontrols", "weaponcontrols", "forcecontrols", "forcecontrols2", "joycontrols", "othercontrols"]

for fname in ("controls.menu", "ingame_controls.menu"):
	orig = open(os.path.join(root, "resolve-assets", "orig", "ui", "jamp", fname), "rb").read().decode("latin-1").replace("\r\n", "\n").split("\n")
	raw = open(os.path.join(root, "resolve-assets", "pk3", "ui", "jamp", fname), "rb").read()
	check(all(b < 128 for b in raw), f"{fname}: caractere fora do ASCII")
	check(b"\r\n" in raw and raw.count(b"\n") == raw.count(b"\r\n"), f"{fname}: fim de linha deve ser CRLF")
	gen = raw.decode("ascii", "replace").replace("\r\n", "\n").split("\n")

	removed = [l for l in difflib.ndiff(orig, gen) if l.startswith("- ")]
	check(not removed, f"{fname}: linhas do original foram removidas ou mudadas: {removed[:3]}")

	text = "\n".join(gen)
	nocomment = re.sub(r"//[^\n]*", "", text)
	check(nocomment.count("{") == nocomment.count("}"), f"{fname}: chaves desbalanceadas")

	# itens da aba
	blocks = re.findall(r"itemDef\s*\{((?:[^{}]|\{[^{}]*\})*)\}", nocomment)
	rs = [b for b in blocks if re.search(r"group\s+resolvecontrols\b", b)]
	check(len(rs) == 8, f"{fname}: esperava 8 itens na aba RESOLVE (1.0.4: Photo mode), achou {len(rs)}")
	names = set(re.findall(r"^\s*name\s+\"?([A-Za-z0-9_]+)", nocomment, re.M))
	for b in rs:
		t = re.search(r"type\s+(\S+)", b).group(1)
		if t == "ITEM_TYPE_BIND":
			cmd = re.search(r'cvar\s+"([^"]+)"', b).group(1)
			check(cmd in binds, f"{fname}: '{cmd}' nao esta na lista de controles do jogo")
		for s in re.findall(r"uiScript\s+([A-Za-z0-9_]+)", b, re.I):
			check(s.lower() in uiscripts, f"{fname}: uiScript desconhecido {s}")
		for h in re.findall(r"(?:show|hide)\s+(highlight\d+)", b):
			check(h in names, f"{fname}: {h} nao existe")
	cmds = [re.search(r'cvar\s+"([^"]+)"', b).group(1) for b in rs if re.search(r'cvar\s+"', b)]
	for c in ("+rs_block", "+altattack", "weapon 1", "rs_menu", "rs_photo"):
		check(c in cmds, f"{fname}: a aba RESOLVE deveria ter '{c}'")

	# cada aba antiga esconde a do Resolve; a do Resolve esconde todas as outras
	for b in blocks:
		m = re.search(r"name\s+([A-Za-z0-9_]+controlbutton2?)\s", b)
		if not m or "action" not in b:
			continue
		act = b[b.index("action"):]
		if m.group(1) == "resolvecontrolbutton":
			for g in TABS:
				check(re.search(r"hide\s+%s\s*;" % g, act), f"{fname}: aba RESOLVE nao esconde {g}")
			check(re.search(r"show\s+resolvecontrols", act), f"{fname}: aba RESOLVE nao se mostra")
		else:
			check(re.search(r"hide\s+resolvecontrols", act), f"{fname}: {m.group(1)} nao esconde a aba RESOLVE")

	check(re.search(r"onopen\s*\{[^}]*hide\s+resolvecontrols", nocomment, re.I), f"{fname}: ao abrir, a aba RESOLVE deve comecar escondida")

	# botão dentro do retângulo do menu
	mr = [float(v) for v in re.search(r"menuDef\s*\{[^}]*?\brect\s+([\d. ]+)", nocomment).group(1).split()]
	br = [float(v) for v in re.search(r"name\s+resolvecontrolbutton\s[^}]*?rect\s+([\d. ]+)", nocomment).group(1).split()]
	full = re.search(r"fullscreen\s+1", nocomment[:600], re.I) is not None
	limit_w, limit_h = (640, 480) if full else (mr[2], mr[3])
	check(br[0] + br[2] <= limit_w and br[1] + br[3] <= limit_h, f"{fname}: botao da aba fora do menu {br}")

for f in fails:
	print("FALHOU:", f)
print(f"{checks} verificacoes, {len(fails)} falhas")
sys.exit(1 if fails else 0)
