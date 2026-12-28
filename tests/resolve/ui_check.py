"""
RESOLVE - confere a interface nova (resolve-assets/pk3/ui/rs) sem abrir o jogo:
  - só ASCII nos .menu; textos (strings.txt) em Latin-1, chave única, inglês e português preenchidos;
  - toda referência @RS_... existe nos textos;
  - palavras-chave de item e de menu existem no leitor do jogo (inclusive as rs*);
  - open/close apontam para menus que existem (novos ou originais), show/hide para grupos ou itens do menu;
  - uiScript existe em ui_main.c; teclas existem na lista de controles; exec de .cfg aponta para o pk3;
  - rsStyle válido (codemp/ui/ui_rs.h); itens dentro da tela de desenho 1920x1080;
  - presets de regras: o padrão igual a rs_cvars.h; cvars dos menus registradas antes da primeira partida;
  - nada do desenho antigo (ui/jamp) volta para o pacote; os menus que o jogo abre pelo nome existem;
  - as listas de menus (menus.txt, ingame.txt) apontam para arquivos que existem e têm "main" e "ingame".
Uso: python3 ui_check.py <raiz do OpenJK>
"""
import os
import re
import sys

root = sys.argv[1]
pk3 = os.path.join(root, "resolve-assets", "pk3")
rsdir = os.path.join(pk3, "ui", "rs")
orig = os.path.join(root, "resolve-assets", "orig", "ui", "jamp")
ui_shared = open(os.path.join(root, "codemp", "ui", "ui_shared.c"), encoding="utf-8", errors="replace").read()
ui_main = open(os.path.join(root, "codemp", "ui", "ui_main.c"), encoding="utf-8", errors="replace").read()
ui_rs_h = open(os.path.join(root, "codemp", "ui", "ui_rs.h"), encoding="utf-8", errors="replace").read()

fails = []
checks = 0


def check(cond, msg):
	global checks
	checks += 1
	if not cond:
		fails.append(msg)


def table(name):
	m = re.search(r"keywordHash_t\s+" + name + r"\[\]\s*=\s*\{(.*?)\n\};", ui_shared, re.S)
	return {k.lower() for k in re.findall(r'\{\s*"([A-Za-z0-9_]+)"', m.group(1))}


item_kw = table("itemParseKeywords")
menu_kw = table("menuParseKeywords") | {"itemdef"}
scripts = {k.lower() for k in re.findall(r'\{\s*"([a-zA-Z0-9_]+)",\s*&?Script_', ui_shared)}
uiscripts = {k.lower() for k in re.findall(r'Q_stricmp\(name, "([A-Za-z0-9_]+)"\)', ui_main)}
binds = set(re.findall(r'^\s*"([^"]+)",', re.search(r"g_bindCommands\[\]\s*=\s*\{(.*?)\};", ui_shared, re.S).group(1), re.M))
styles = {int(n) for n in re.findall(r"//\s*(\d+)\s", ui_rs_h)}
check(len(styles) >= 20, "não achei a lista de componentes em ui_rs.h")

# o que o menu original prepara ao abrir, o refeito também tem de preparar (a lista de demos ficou vazia por isso)
def open_scripts(folder):
	out = {}
	for fn in sorted(os.listdir(folder)):
		if not fn.endswith(".menu"):
			continue
		t = re.sub(r"/\*.*?\*/", "", open(os.path.join(folder, fn), encoding="latin-1").read(), flags=re.S)
		t = re.sub(r"//[^\n]*", "", t)
		for block in re.split(r"\bmenuDef\b", t)[1:]:
			head = re.split(r"\bitemDef\b", block, maxsplit=1)[0]
			name = re.search(r'\bname\s+"?(\w+)', head)
			op = re.search(r"\bonOpen\s*\{(.*?)\}", block, re.S)
			if name:
				out.setdefault(name.group(1).lower(), {s.lower() for s in re.findall(r'uiScript\s+"?(\w+)', op.group(1), re.I)} if op else set())
	return out


# desnecessários no desenho novo: aba da Força fica em outra tela; vídeo mexe direto nas cvars; realce do mouse é do componente
not_needed = {("ingame_siegeclass", "setsiegeobjbuttons"), ("ingame_player2", "updateforcestatus"), ("setup_menu", "getvideosetup"), ("ingame_setup", "getvideosetup"), ("ingame_callvote", "clearmouseover")}
old_open, new_open = open_scripts(orig), open_scripts(rsdir)
for menu in sorted(set(old_open) & set(new_open)):
	for s in sorted(old_open[menu] - new_open[menu]):
		check((menu, s) in not_needed, f"{menu}: o original roda uiScript {s} ao abrir, e o novo não")

# textos
raw = open(os.path.join(rsdir, "strings.txt"), "rb").read()
strings = {}
for line in raw.decode("latin-1").splitlines():
	if not line or line.startswith("#"):
		continue
	parts = line.split("\t")
	check(len(parts) == 3, "strings.txt: linha sem 3 colunas: " + line[:40])
	if len(parts) == 3:
		check(parts[0] not in strings, "strings.txt: chave repetida " + parts[0])
		check(parts[1] and parts[2], "strings.txt: idioma vazio em " + parts[0])
		strings[parts[0]] = parts[1:]

# nomes de todos os menus que existem: novos e originais
def menu_names(path):
	t = open(path, encoding="latin-1").read()
	return [n for n in re.findall(r'menuDef\s*\{\s*name\s+"?([A-Za-z0-9_]+)', t, re.I)]


known_menus = {"all"}
for f in os.listdir(rsdir):
	if f.endswith(".menu"):
		known_menus |= {n.lower() for n in menu_names(os.path.join(rsdir, f))}
pk3_files = set()
for d, _, fs in os.walk(pk3):
	for f in fs:
		pk3_files.add(os.path.relpath(os.path.join(d, f), pk3).replace(os.sep, "/").lower())

TOK = re.compile(r'"[^"]*"|//[^\n]*|[{};]|[^\s{};"]+')


def tokens(text):
	return [t for t in TOK.findall(text) if not t.startswith("//")]


def block(toks, i):
	"""toks[i] == '{' ; devolve (conteúdo, índice depois do '}')"""
	depth, j = 0, i
	while j < len(toks):
		if toks[j] == "{":
			depth += 1
		elif toks[j] == "}":
			depth -= 1
			if depth == 0:
				return toks[i + 1:j], j + 1
		j += 1
	check(False, "bloco sem fim")
	return toks[i + 1:], len(toks)


def unq(t):
	return t[1:-1] if t.startswith('"') else t


def script_cmds(toks):
	cmds, cur = [], []
	for t in toks:
		if t == ";":
			if cur:
				cmds.append(cur)
			cur = []
		else:
			cur.append(unq(t))
	if cur:
		cmds.append(cur)
	return cmds


def check_scripts(where, toks, groups):
	for c in script_cmds(toks):
		name = c[0].lower()
		check(name in scripts or name == "uiscript", f"{where}: comando desconhecido '{c[0]}'")
		if name == "uiscript":
			check(len(c) > 1 and c[1].lower() in uiscripts, f"{where}: uiScript desconhecido {c[1:]}")
		if name in ("open", "close"):
			check(len(c) > 1 and c[1].lower() in known_menus, f"{where}: {name} de menu inexistente {c[1:]}")
		if name in ("show", "hide"):
			check(len(c) > 1 and c[1].lower() in groups, f"{where}: {name} de grupo inexistente {c[1:]}")
		if name == "exec" and len(c) > 1 and c[1].startswith("exec "):
			check(c[1].split()[1].lower() in pk3_files, f"{where}: {c[1]} não está no pk3")


menus_seen = 0
for fname in sorted(os.listdir(rsdir)):
	if not fname.endswith(".menu"):
		continue
	data = open(os.path.join(rsdir, fname), "rb").read()
	check(all(b < 128 for b in data), f"{fname}: caractere fora do ASCII")
	text = data.decode("ascii", "replace")
	for ref in set(re.findall(r"@(RS_[A-Za-z0-9_]+)", text)):
		check(ref in strings, f"{fname}: texto {ref} não está em strings.txt")
	toks = tokens(text)
	i = 0
	while i < len(toks):
		if toks[i].lower() == "menudef":
			body, i = block(toks, i + 1)
			menus_seen += 1
			# primeiro passo: nomes e grupos
			groups, j = set(), 0
			items = []
			while j < len(body):
				if body[j].lower() == "itemdef":
					ib, j = block(body, j + 1)
					items.append(ib)
					for k in range(len(ib) - 1):
						if ib[k].lower() in ("group", "name"):
							groups.add(unq(ib[k + 1]).lower())
					continue
				j += 1
			mname = unq(body[body.index("name") + 1]) if "name" in body else "?"
			# palavras-chave do menu e scripts
			j = 0
			while j < len(body):
				kw = body[j].lower()
				if kw == "itemdef":
					_, j = block(body, j + 1)
					continue
				if kw in ("onopen", "onclose", "onesc"):
					sb, j = block(body, j + 1)
					check_scripts(f"{mname} {kw}", sb, groups)
					continue
				if re.match(r"^[a-z]", kw) and not re.match(r"^-?[0-9.]+$", kw):
					check(kw in menu_kw, f"{mname}: palavra-chave de menu desconhecida '{body[j]}'")
				j += 1
			for ib in items:
				k = 0
				iname = "?"
				props = {}
				while k < len(ib):
					kw = ib[k].lower()
					if k + 1 < len(ib) and ib[k + 1] == "{":
						sb, k = block(ib, k + 1)
						props[kw] = sb
						check(kw in item_kw, f"{mname}: palavra-chave desconhecida '{kw}'")
						continue
					if re.match(r"^[a-z]", kw) and not kw.startswith("@") and kw not in ("decoration", "autowrapped"):
						if kw in item_kw:
							props[kw] = ib[k + 1:k + 5]
							if kw == "name":
								iname = unq(ib[k + 1])
					k += 1
				for ev in ("action", "mouseenter", "mouseexit"):
					if ev in props:
						check_scripts(f"{mname}/{iname} {ev}", props[ev], groups)
				if "rsstyle" in props:
					check(int(props["rsstyle"][0]) in styles, f"{mname}/{iname}: rsStyle {props['rsstyle'][0]} não existe")
				if "type" in props and props["type"][0] == "13":
					cmd = unq(props["cvar"][0]) if "cvar" in props else None
					check(cmd in binds, f"{mname}/{iname}: tecla '{cmd}' fora da lista de controles")
				if "rect" in props and props.get("type", ["0"])[0] != "7":	# modelos 3D usam retângulo maior que a tela de propósito
					x, y, w, h = (float(v) for v in props["rect"][:4])
					check(x >= 0 and y >= 0 and x + w <= 1920.5 and (y + h <= 1080.5 or "rsflow" in props),	# com rsFlow a linha sobe
						 f"{mname}/{iname}: fora da tela de desenho {x},{y},{w},{h}")
		else:
			i += 1
check(menus_seen >= 9, f"esperava ao menos 9 menus novos, achei {menus_seen}")

# listas de menus
for lst, need in (("menus.txt", "main"), ("ingame.txt", "ingame")):
	t = open(os.path.join(rsdir, lst), encoding="ascii").read()
	files = re.findall(r'loadMenu\s*\{\s*"([^"]+)"', t)
	names = set()
	for f in files:
		if f.startswith("ui/rs/"):
			p = os.path.join(pk3, f)
		else:
			p = os.path.join(root, "resolve-assets", "orig", f)
			check(False, f"{lst}: {f} é um menu original")
		check(os.path.exists(p), f"{lst}: {f} não existe")
		if os.path.exists(p):
			names |= {n.lower() for n in menu_names(p)}
	check(need in names, f"{lst}: falta o menu {need}")
	check(len(files) == len(set(files)), f"{lst}: arquivo repetido")

# menus que o jogo abre ou procura pelo nome
for need in ("main", "ingame", "joinserver", "password_request", "error_popmenu", "playermenu", "ingame_player", "ingame_playerforce",
			 "ingame_siegeclass", "ingame_siegeobjectives", "ingame_voicechat", "siege_popmenu"):
	check(need in known_menus, f"falta o menu {need}, que o jogo procura")
for f in ("Inter", "JetBrainsMono", "Rajdhani"):
	check(os.path.isfile(os.path.join(pk3, "fonts", "licencas", f"OFL-{f}.txt")), f"falta a licença da fonte {f}")
check(not os.path.isdir(os.path.join(pk3, "ui", "jamp")), "o pacote voltou a ter menus do desenho antigo (ui/jamp)")

# toda tecla da lista de controles do jogo que o menu original mostrava continua no menu novo
every = "".join(open(os.path.join(rsdir, f), encoding="latin-1").read() for f in ("settings.menu", "ingame_settings.menu"))
shown = {b.lower() for b in re.findall(r'type\s+13\s.*?cvar\s+"([^"]+)"', every, re.S)}
before = {b.lower() for b in re.findall(r'type\s+ITEM_TYPE_BIND.*?cvar\s+"([^"]+)"', open(os.path.join(orig, "controls.menu"), encoding="latin-1").read(), re.S)}
check(not before - shown, f"teclas do menu original que sumiram: {sorted(before - shown)}")
for c in ("+rs_block", "+rs_kick", "+altattack", "weapon 1", "rs_menu", "rs_photo"):
	check(c in shown, f"falta a tecla {c}")

# cvars: as do cgame original precisam ser registradas pela ui com o mesmo padrão (antes da primeira partida não existem)
xc = open(os.path.join(root, "codemp", "cgame", "cg_xcvar.h"), encoding="latin-1").read()
defs = {n.lower(): v for n, v in re.findall(r'XCVAR_DEF\(\s*(\w+),\s*"([^"]*)"', xc)}
uix = open(os.path.join(root, "codemp", "ui", "ui_xcvar.h"), encoding="latin-1").read().lower()
rs_c = open(os.path.join(root, "codemp", "ui", "ui_rs.c"), encoding="utf-8").read()
mine = {n.lower(): v for n, v in re.findall(r'\{ "(cg_\w+)", "([^"]*)", CVAR', rs_c)}
used = {c.lower() for f in os.listdir(rsdir) if f.endswith(".menu") for c in re.findall(r'\bcvar(?:Float)?\s+"(cg_\w+)"', open(os.path.join(rsdir, f), encoding="latin-1").read())}
for c in sorted(used):
	if c in defs and "xcvar_def( %s," % c not in uix:
		check(mine.get(c) == defs[c], f"ui_rs.c: {c} deveria ser registrada com o padrão {defs[c]}")

# presets: o padrão tem os valores de rs_cvars.h; os outros mudam a janela do perfeito
defaults = dict(re.findall(r'RS_CVAR\(\s*([a-zA-Z0-9_]+),\s*"([^"]*)"', open(os.path.join(root, "codemp/game/rs_cvars.h"), encoding="utf-8").read()))
host = set(re.findall(r'RS_CVAR\(\s*([a-zA-Z0-9_]+),\s*"[^"]*",\s*RS_HOST', open(os.path.join(root, "codemp/game/rs_cvars.h"), encoding="utf-8").read())) | {"rs_lang", "rs_restartHour"}	# 1.3.4
known = set(defaults) | set(re.findall(r"RS_CVAR\(\s*([a-zA-Z0-9_]+)", open(os.path.join(root, "codemp/cgame/rs_cg_cvars.h"), encoding="utf-8").read()))
presets = {k: dict(re.findall(r'^seta? (\S+) "([^"]*)"', open(os.path.join(pk3, f"resolve_{k}.cfg"), encoding="ascii").read(), re.M)) for k in ("padrao", "treino", "hardcore")}
for key, vals in presets.items():
	for name in vals:
		check(name in known or name == "ui_rsPreset", f"preset {key}: cvar desconhecida {name}")
for name, v in defaults.items():
	if name in ("rs_version", "rs_debug", "rs_public"):	# as que o servidor calcula
		continue
	if name in ("rs_dismember", "rs_dismemberChance", "rs_deathPush") or name in host:	# gosto de quem joga, e como o servidor funciona: preset não mexe
		check(all(name not in p for p in presets.values()), f"preset não deveria mudar {name}")
		continue
	check(presets["padrao"].get(name) == v, f"preset padrao: {name} deveria ser {v}")
check(int(presets["treino"]["rs_pbWindow"]) > int(defaults["rs_pbWindow"]) > int(presets["hardcore"]["rs_pbWindow"]), "treino com janela maior e hardcore com janela menor que o padrao")

for f in fails:
	print("FALHOU:", f)
print(f"{checks} verificacoes, {len(fails)} falhas ({menus_seen} menus, {len(strings)} textos)")
sys.exit(1 if fails else 0)
