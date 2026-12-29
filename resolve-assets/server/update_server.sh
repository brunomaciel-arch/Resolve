#!/bin/sh
# RESOLVE - atualiza o mod no servidor (contas, punicoes e ajustes ficam em data/ e nao mudam)
# RESOLVE - updates the mod on the server (accounts, penalties and settings live in data/ and stay as they are)
#   sh update_server.sh                     baixa a ultima versao do GitHub / downloads the latest from GitHub
#   sh update_server.sh RESOLVE-1.3.5.zip   usa este arquivo / uses this file
#   sh update_server.sh openjk              atualiza o OpenJK / updates OpenJK
set -e
cd "$(dirname "$0")"
OWNER=$(stat -c %U:%G .)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
service() { command -v systemctl > /dev/null && systemctl cat resolve-server > /dev/null 2>&1; }

if [ "$1" = openjk ]; then
	curl -fL --retry 3 -o "$TMP/o.tar.gz" https://github.com/JACoders/OpenJK/releases/download/latest/OpenJK-linux-x86_64.tar.gz
	tar -C "$TMP" -xzf "$TMP/o.tar.gz"
	[ ! -f openjkded.x86_64 ] || cp -p openjkded.x86_64 openjkded.x86_64.old
	cp "$TMP/openjkded.x86_64" openjkded.new
	chmod 755 openjkded.new
	mv -f openjkded.new openjkded.x86_64
	chown "$OWNER" openjkded.x86_64 2>/dev/null || true
	echo "OpenJK atualizado; o anterior ficou em openjkded.x86_64.old / OpenJK updated; the old one is openjkded.x86_64.old"
else
	ZIP=$1
	if [ -z "$ZIP" ]; then
		URL=$(curl -fsSL https://api.github.com/repos/brunomaciel-arch/resolve/releases/latest |
			grep -o 'https://[^"]*/RESOLVE-[^"]*\.zip' | head -1)
		[ -n "$URL" ] || { echo "Nao achei a ultima versao no GitHub / Could not find the latest version on GitHub" >&2; exit 1; }
		echo "$URL"
		ZIP="$TMP/r.zip"
		curl -fL --retry 3 -o "$ZIP" "$URL"
	fi
	unzip -q "$ZIP" -d "$TMP/z"
	NEW=$(find "$TMP/z" -maxdepth 3 -name jampgamex86_64.so -path '*/resolve/*' | head -1)
	[ -n "$NEW" ] || { echo "Este zip nao tem o Resolve / This zip has no Resolve in it" >&2; exit 1; }
	NEW=$(dirname "$NEW")
	KIT=$(dirname "$NEW")/server
	rm -rf resolve.new
	cp -r "$NEW" resolve.new
	rm -rf resolve.old
	[ ! -d resolve ] || mv resolve resolve.old
	mv resolve.new resolve
	for f in start_server.sh update_server.sh install_server.sh LEIAME_SERVIDOR.txt README_SERVER.txt; do
		if [ -f "$KIT/$f" ]; then
			cp "$KIT/$f" ".$f.new"
			case $f in *.sh) chmod 755 ".$f.new" ;; esac
			mv -f ".$f.new" "$f"
		fi
	done
	chown -R "$OWNER" resolve ./*.sh ./*.txt 2>/dev/null || true
	echo "Resolve atualizado; o anterior ficou em resolve.old / Resolve updated; the old one is in resolve.old"
fi
if service; then
	systemctl restart resolve-server && echo "Servidor reaberto. / Server reopened."
else
	echo "Reabra o servidor para valer. / Reopen the server to use it."
fi
