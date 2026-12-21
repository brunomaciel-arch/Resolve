"""
RESOLVE - confere o resolve.menu contra o parser de menus do proprio jogo
(codemp/ui/ui_shared.c), sem precisar abrir o jogo:
  - chaves balanceadas, aspas fechadas, so ASCII;
  - toda palavra-chave existe nas tabelas do parser (itemDef e menuDef);
  - numero de argumentos das palavras-chave usadas;
  - "type" antes das chaves que dependem do tipo (cvarFloat, cvarFloatList...);
  - defines conhecidos (codemp/ui/menudef.h);
  - cvars citadas existem nas listas do Resolve;
  - teclas de bind existem na lista de comandos do menu de controles;
  - scripts usam comandos que o jogo conhece; exec de .cfg aponta para arquivos do pk3;
  - nada sai da tela de 640x480 e itens que aceitam clique nao se sobrepoem.
Uso: python3 menu_check.py <raiz do OpenJK>
"""
import os
import re
import sys

root = sys.argv[1]
menu_path = os.path.join(root, "resolve-assets", "pk3", "ui", "jamp", "resolve.menu")
ui_shared = open(os.path.join(root, "codemp", "ui", "ui_shared.c"), encoding="utf-8", errors="replace").read()
ui_main = open(os.path.join(root, "codemp", "ui", "ui_main.c"), encoding="utf-8", errors="replace").read()
menudef = open(os.path.join(root, "codemp", "ui", "menudef.h"), encoding="utf-8", errors="replace").read()
raw = open(menu_path, "rb").read()

fails = []
checks = 0


def check(cond, msg):
    global checks
    checks += 1
    if not cond:
        fails.append(msg)


check(all(b < 128 for b in raw), "o menu tem caractere fora do ASCII")
text = raw.decode("ascii", "replace")


def table(name):
    m = re.search(r"keywordHash_t\s+" + name + r"\[\]\s*=\s*\{(.*?)\n\};", ui_shared, re.S)
    return {k.lower() for k in re.findall(r'\{\s*"([A-Za-z0-9_]+)"', m.group(1))}


item_kw = table("itemParseKeywords")
menu_kw = table("menuParseKeywords")
defines = dict(re.findall(r"#define\s+([A-Z_0-9]+)\s+(-?\d+)", menudef))
scripts = {k.lower() for k in re.findall(r'\{\s*"([a-zA-Z0-9_]+)",\s*&?Script_', ui_shared)}
binds = set(re.findall(r'^\s*"([^"]+)",', re.search(r"g_bindCommands\[\]\s*=\s*\{(.*?)\};", ui_shared, re.S).group(1), re.M))
uiscripts = {k.lower() for k in re.findall(r'Q_stricmp\(name, "([A-Za-z0-9_]+)"\)', ui_main)}


def cvars(path):
    return set(re.findall(r"RS_CVAR\(\s*([a-zA-Z0-9_]+)", open(os.path.join(root, path), encoding="utf-8").read()))


known_cvars = cvars("codemp/game/rs_cvars.h") | cvars("codemp/cgame/rs_cg_cvars.h")
pk3_files = set()
for d, _, fs in os.walk(os.path.join(root, "resolve-assets", "pk3")):
    for f in fs:
        pk3_files.add(f.lower())

# --- tokens (como o pré-processador do jogo: //, /* */, "strings", { })
toks = []
i = 0
while i < len(text):
    c = text[i]
    if text.startswith("//", i):
        i = text.find("\n", i)
        i = len(text) if i < 0 else i
    elif text.startswith("/*", i):
        j = text.find("*/", i)
        check(j >= 0, "comentario /* sem fim")
        i = len(text) if j < 0 else j + 2
    elif c == '"':
        j = text.find('"', i + 1)
        check(j >= 0, "aspas sem fechar")
        toks.append(("s", text[i + 1:j]))
        i = j + 1
    elif c in "{};":
        toks.append(("p", c))
        i += 1
    elif c.isspace():
        i += 1
    else:
        j = i
        while j < len(text) and not text[j].isspace() and text[j] not in '{};"':
            j += 1
        toks.append(("w", text[i:j]))
        i = j

check(sum(1 for t in toks if t == ("p", "{")) == sum(1 for t in toks if t == ("p", "}")), "chaves desbalanceadas")

NUM = re.compile(r"^-?\d+(\.\d+)?$")


def is_num(t):
    return t[0] == "w" and (NUM.match(t[1]) or t[1] in defines)


ARGS = {  # palavra-chave: quantos números (n) / string (s) / bloco (b) / nada (0)
    "rect": "nnnn", "forecolor": "nnnn", "backcolor": "nnnn", "bordercolor": "nnnn", "focuscolor": "nnnn",
    "desccolor": "nnnn", "outlinecolor": "nnnn", "disablecolor": "nnnn",
    "textscale": "n", "font": "n", "type": "n", "style": "n", "border": "n", "bordersize": "n",
    "textalign": "n", "textalignx": "n", "textaligny": "n", "visible": "n", "fullscreen": "n",
    "descx": "n", "descy": "n", "descscale": "n", "descalignment": "n",
    "name": "s", "text": "s", "desctext": "s", "cvar": "s", "group": "s",
    "cvarfloat": "snnn", "cvarfloatlist": "b", "cvarstrlist": "b", "action": "b", "onopen": "b", "onesc": "b",
    "onclose": "b", "mouseenter": "b", "mouseexit": "b", "decoration": "",
}
TYPED = {"cvarfloat", "cvarfloatlist", "cvarstrlist", "maxchars", "maxpaintchars", "feeder", "elementwidth"}

items = []


def read_block(k):
    """k aponta para '{'; devolve (tokens de dentro, índice depois do '}')"""
    depth, j, inner = 0, k, []
    while j < len(toks):
        t = toks[j]
        if t == ("p", "{"):
            depth += 1
            if depth > 1:
                inner.append(t)
        elif t == ("p", "}"):
            depth -= 1
            if depth == 0:
                return inner, j + 1
            inner.append(t)
        else:
            inner.append(t)
        j += 1
    check(False, "bloco sem fim")
    return inner, j


def parse_args(kw, j, where):
    spec = ARGS.get(kw)
    if spec is None:
        return None, j + 1  # palavra-chave válida sem checagem de argumentos: pula um valor
    vals = []
    for s in spec:
        if s == "n":
            check(j < len(toks) and is_num(toks[j]), f"{where}: '{kw}' espera numero, veio {toks[j] if j < len(toks) else 'fim'}")
            vals.append(toks[j][1]); j += 1
        elif s == "s":
            check(j < len(toks) and toks[j][0] in ("s", "w"), f"{where}: '{kw}' espera texto")
            vals.append(toks[j][1]); j += 1
        elif s == "b":
            check(j < len(toks) and toks[j] == ("p", "{"), f"{where}: '{kw}' espera bloco {{ }}")
            inner, j = read_block(j)
            vals.append(inner)
    return vals, j


def check_script(inner, where):
    cmds, cur = [], []
    for t in inner:
        if t == ("p", ";"):
            if cur:
                cmds.append(cur)
            cur = []
        else:
            cur.append(t[1])
    if cur:
        cmds.append(cur)
    for c in cmds:
        name = c[0].lower()
        if name == "uiscript":
            check(len(c) > 1 and c[1].lower() in uiscripts, f"{where}: uiScript desconhecido {c[1:]}")
        else:
            check(name in scripts, f"{where}: comando de script desconhecido '{c[0]}'")
        if name == "exec":
            cmd = c[1] if len(c) > 1 else ""
            first = cmd.split()[0] if cmd.split() else ""
            check(first in ("rs_tela", "exec", "rs_menu"), f"{where}: exec de comando inesperado '{cmd}'")
            if first == "exec":
                check(cmd.split()[1].lower() in pk3_files, f"{where}: {cmd.split()[1]} nao esta no pk3")
        if name == "setcvar":
            check(c[1] in known_cvars, f"{where}: setcvar de cvar desconhecida {c[1]}")
        if name == "setfocus":
            check(c[1] in names, f"{where}: setfocus para item inexistente {c[1]}")


names = set(t[1] for k, t in enumerate(toks) if k > 0 and toks[k - 1] == ("w", "name"))

# --- estrutura: { menuDef { ... itemDef { ... } ... } }
check(toks[0] == ("p", "{") and toks[1] == ("w", "menuDef") and toks[2] == ("p", "{"), "o arquivo deve comecar com { menuDef {")
j = 3
menu_scripts = []
while j < len(toks) and toks[j] != ("p", "}"):
    kw = toks[j][1].lower()
    if kw == "itemdef":
        inner, j = read_block(j + 1)
        items.append(inner)
        continue
    check(kw in menu_kw, f"menuDef: palavra-chave desconhecida '{toks[j][1]}'")
    vals, j = parse_args(kw, j + 1, "menuDef")
    if kw in ("onopen", "onesc", "onclose") and vals:
        menu_scripts.append((kw, vals[0]))

for kw, inner in menu_scripts:
    check_script(inner, "menuDef " + kw)

rects = []
for inner in items:
    toks_saved = toks
    toks = inner
    k = 0
    seen_type = False
    props = {}
    name = "?"
    while k < len(toks):
        kw = toks[k][1].lower()
        check(toks[k][0] == "w" and kw in item_kw, f"item {name}: palavra-chave desconhecida '{toks[k][1]}'")
        if kw in TYPED:
            check(seen_type, f"item {name}: '{kw}' antes de 'type' (o jogo ignora)")
        vals, k = parse_args(kw, k + 1, "item " + name)
        props[kw] = vals
        if kw == "type":
            seen_type = True
        if kw == "name":
            name = vals[0]
    toks = toks_saved
    for kw in ("action", "onfocus", "mouseenter"):
        if kw in props:
            check_script(props[kw][0], f"item {name} {kw}")
    t = props.get("type", ["0"])[0]
    tval = int(defines.get(t, t))
    cv = props.get("cvar", [None])[0] or (props.get("cvarfloat") or [None])[0]
    if tval == int(defines["ITEM_TYPE_BIND"]):
        check(cv in binds, f"item {name}: bind de '{cv}' nao esta na lista de controles do jogo")
    elif cv:
        check(cv in known_cvars, f"item {name}: cvar desconhecida '{cv}'")
    if "cvarfloatlist" in props:
        lst = props["cvarfloatlist"][0]
        check(len(lst) >= 2 and len(lst) % 2 == 0 and all(lst[i][0] == "s" and is_num(lst[i + 1]) for i in range(0, len(lst), 2)),
              f"item {name}: cvarFloatList deve ser pares \"texto\" numero")
    if "rect" in props:
        x, y, w, h = (float(v) for v in props["rect"])
        check(x >= 0 and y >= 0 and x + w <= 640 and y + h <= 480, f"item {name}: fora da tela {x},{y},{w},{h}")
        if "decoration" not in props:
            rects.append((name, x, y, w, h))
    check("visible" in props, f"item {name}: sem 'visible 1'")

for a in range(len(rects)):
    for b in range(a + 1, len(rects)):
        n1, x1, y1, w1, h1 = rects[a]
        n2, x2, y2, w2, h2 = rects[b]
        check(x1 + w1 <= x2 or x2 + w2 <= x1 or y1 + h1 <= y2 or y2 + h2 <= y1, f"itens clicaveis sobrepostos: {n1} e {n2}")

# --- presets: o padrão tem exatamente os valores de rs_cvars.h; os outros mudam a janela do perfeito
defaults = dict(re.findall(r'RS_CVAR\(\s*([a-zA-Z0-9_]+),\s*"([^"]*)"', open(os.path.join(root, "codemp/game/rs_cvars.h"), encoding="utf-8").read()))
presets = {}
for key in ("padrao", "treino", "hardcore"):
    path = os.path.join(root, "resolve-assets", "pk3", f"resolve_{key}.cfg")
    check(os.path.exists(path), f"preset {key} ausente")
    if not os.path.exists(path):
        continue
    vals = dict(re.findall(r'^seta? (\S+) "([^"]*)"', open(path, encoding="ascii").read(), re.M))
    presets[key] = vals
    for name in vals:
        check(name in known_cvars or name == "ui_rsPreset", f"preset {key}: cvar desconhecida {name}")
for name, v in defaults.items():
    if name in ("rs_version", "rs_debug"):
        continue
    if name in ("rs_dismember", "rs_dismemberChance", "rs_deathPush"):  # gosto de quem joga: preset não mexe
        check(all(name not in p for p in presets.values()), f"preset não deveria mudar {name}")
        continue
    check(presets.get("padrao", {}).get(name) == v, f"preset padrao: {name} deveria ser {v}")
check(int(presets["treino"]["rs_pbWindow"]) > int(defaults["rs_pbWindow"]) > int(presets["hardcore"]["rs_pbWindow"]),
      "treino com janela maior e hardcore com janela menor que o padrao")

for f in fails:
    print("FALHOU:", f)
print(f"{checks} verificacoes, {len(fails)} falhas ({len(items)} itens)")
sys.exit(1 if fails else 0)
