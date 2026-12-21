"""
RESOLVE — gera docs/CVARS.md a partir das listas de cvars do código
(codemp/game/rs_cvars.h e codemp/cgame/rs_cg_cvars.h), para a referência
nunca ficar diferente do jogo. As descrições são as do /rs_info (português).

Uso (na raiz do OpenJK): python3 resolve-assets/github/gen_cvar_docs.py [--check]
Com --check só confere se docs/CVARS.md está em dia (sai com 1 se não estiver).
"""
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(ROOT, "docs", "CVARS.md")

CVAR = re.compile(r'^RS_CVAR\(\s*(\w+),\s*"([^"]*)",\s*([\w|]+),\s*"(.*)"\s*\)\s*$')
SECTION = re.compile(r"^// --- (.+?) -+$")

SECTIONS_EN = {
	"Geral": "General",
	"Bloqueio perfeito": "Perfect block",
	"Bloqueio normal e ruim": "Normal and poor block, guard",
	"Postura": "Posture",
	"Especiais, finta e pose": "Specials, feint and stance",
	"Câmera e Photo mode (1.0.4)": "Camera and Photo mode (1.0.4)",
	"Morte (1.0.4)": "Death: dismemberment and push (1.0.4)",
	"Bots": "Bots",
}


def parse(path):
	groups, cur = [], None
	for line in open(path, encoding="utf-8"):
		line = line.rstrip()
		m = SECTION.match(line)
		if m:
			cur = [m.group(1), []]
			groups.append(cur)
			continue
		m = CVAR.match(line)
		if m:
			if cur is None:
				cur = ["", []]
				groups.append(cur)
			cur[1].append(m.groups())
	return groups


def table(rows, kind):
	out = ["| Cvar | Default | Descrição (pt-BR) |", "|---|---|---|"]
	for name, default, flags, desc in rows:
		desc = desc.replace("|", "\\|")
		out.append(f"| `{name}` | {f'`{default}`' if default else '(empty)'} | {desc} |")
	return out


def build():
	lines = [
		"# Resolve — cvar reference",
		"",
		"> Generated from `codemp/game/rs_cvars.h` and `codemp/cgame/rs_cg_cvars.h` by",
		"> `resolve-assets/github/gen_cvar_docs.py`. Descriptions are the ones the game prints",
		"> with `/rs_info` (Portuguese). Do not edit by hand.",
		"",
		"**Server rules** are archived and sent to every client through the system info, so a",
		"server sets them for everyone (in your own game they change at once). **Client** cvars",
		"are personal options saved in each player's config.",
		"",
		"In game: `/rs_info` lists the current values, `/rs_info tudo` explains every one and",
		"`/rs_info <cvar>` explains just one. The Resolve menu (F7) has presets for the rules.",
		"",
	]
	for title, path, who in (("Server rules", "codemp/game/rs_cvars.h", "server"),
							 ("Client (HUD, camera, saber and death effects)", "codemp/cgame/rs_cg_cvars.h", "client")):
		lines += [f"## {title}", ""]
		for sec, rows in parse(os.path.join(ROOT, path)):
			if not rows:
				continue
			if sec:
				lines += [f"### {SECTIONS_EN.get(sec, sec)}", ""]
			lines += table(rows, who) + [""]
	return "\n".join(lines)


def main():
	text = build()
	if "--check" in sys.argv:
		cur = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
		if cur != text:
			print("docs/CVARS.md desatualizado: rode resolve-assets/github/gen_cvar_docs.py")
			sys.exit(1)
		print("docs/CVARS.md em dia")
		return
	os.makedirs(os.path.dirname(OUT), exist_ok=True)
	with open(OUT, "w", encoding="utf-8", newline="\n") as f:
		f.write(text)
	print(OUT)


if __name__ == "__main__":
	main()
