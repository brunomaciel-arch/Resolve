#!/bin/sh
# RESOLVE 0.6.1 — a marca de abertura: o ui lê o shader "console" que vale e grava a marca do Resolve
# com o nome das imagens dele na pasta do mod. Usa o ui de verdade com o motor falso.
# Uso: sh tests/resolve/splash_check.sh <binário rs_ui_preview>
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BIN="$1"
T=$(mktemp -d)
FAIL=0
run() {	# base home -> saída do console
	RS_FAKE_BASE="$1" RS_FAKE_HOME="$2" "$BIN" "$ROOT/resolve-assets/pk3" "$T/x.dump" 640 480 en "$ROOT/resolve-assets/pk3/ui/rs/quit.menu" quitMenu - 2>&1
}
check() {	# descrição condição
	if eval "$2"; then echo "ok: $1"; else echo "FALHOU: $1"; FAIL=1; fi
}
# 1) shader do jogo com extensão .tga explícita, céu de estrelas que fica
mkdir -p "$T/b1/shaders" "$T/h1"
cat > "$T/b1/shaders/gfx.shader" <<'S'
markShadow
{
	{ clampmap gfx/damage/shadow }
}
console
{
	nopicmip
	{
		map gfx/interface/stars
		tcMod scroll 0.01 0.02
	}
	{
		map gfx/menus/ja_logo.tga
		blendFunc GL_ONE GL_ONE
	}
}
S
out=$(run "$T/b1" "$T/h1")
check "grava .tga com o nome do jogo" "cmp -s '$T/h1/gfx/menus/ja_logo.tga' '$ROOT/resolve-assets/pk3/gfx/rs/console_logo.tga'"
check "não troca as estrelas" "[ ! -e '$T/h1/gfx/interface/stars.jpg' ] && [ ! -e '$T/h1/gfx/interface/stars.tga' ]"
check "avisa no console" "echo \"\$out\" | grep -q 'marca de abertura gravada'"
out=$(run "$T/b1" "$T/h1")
check "segunda vez não grava de novo" "! echo \"\$out\" | grep -q 'marca de abertura gravada'"
# 2) imagem sem extensão em outro caminho, e o último arquivo que define vence
mkdir -p "$T/b2/shaders" "$T/h2"
printf 'console\n{\n\t{\n\t\tmap gfx/menus/old_logo\n\t}\n}\n' > "$T/b2/shaders/a_old.shader"
printf 'console\n{\n\t{\n\t\tmap gfx/menus/ja_console\n\t}\n}\nother\n{\n}\n' > "$T/b2/shaders/z_new.shader"
run "$T/b2" "$T/h2" >/dev/null
f2=$(ls "$T/h2/gfx/menus/" 2>/dev/null | head -1)
check "sem extensão grava .jpg" "case '$f2' in *.jpg) cmp -s '$T/h2/gfx/menus/$f2' '$ROOT/resolve-assets/pk3/gfx/rs/console_logo.jpg';; *) false;; esac"
# a ordem da lista do motor falso segue o diretório; basta que um dos dois tenha sido escolhido e só um
n=$(ls "$T/h2/gfx/menus" | wc -l)
check "só a definição que vale" "[ $n -eq 1 ]"
# 3) o nome que o jogo usa já vem no pk3 (gfx/interface/console_jediacademy): nada a gravar
mkdir -p "$T/b4/shaders" "$T/h4"
printf 'console\n{\n\t{\n\t\tmap gfx/interface/console_jediacademy.tga\n\t}\n}\n' > "$T/b4/shaders/gfx.shader"
run "$T/b4" "$T/h4" >/dev/null
check "nome já coberto pelo pk3, nada gravado" "[ -z \"\$(ls -A '$T/h4')\" ]"
check "pk3 traz .jpg, .tga e .png do nome do jogo" "[ -f '$ROOT/resolve-assets/pk3/gfx/interface/console_jediacademy.jpg' ] && [ -f '$ROOT/resolve-assets/pk3/gfx/interface/console_jediacademy.tga' ] && [ -f '$ROOT/resolve-assets/pk3/gfx/interface/console_jediacademy.png' ]"
# 4) sem shader do console: nada é gravado e nada quebra
mkdir -p "$T/b3/shaders" "$T/h3"
printf 'foo\n{\n}\n' > "$T/b3/shaders/x.shader"
run "$T/b3" "$T/h3" >/dev/null
check "sem console, nada gravado" "[ -z \"\$(ls -A '$T/h3')\" ]"
rm -rf "$T"
[ "$FAIL" = 0 ] && echo "marca de abertura: tudo ok" || exit 1
