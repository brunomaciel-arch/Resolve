#!/bin/sh
# RESOLVE - abre o servidor dedicado e o reabre se ele cair / opens the dedicated server and reopens it after a crash
# Uso / Usage:  ./start_server.sh          Ajustes / Settings: data/server.conf
# Nesta janela: digite comandos do servidor; "quit" reabre; Ctrl+C fecha de vez.
# In this window: type server commands; "quit" reopens; Ctrl+C closes for good.
cd "$(dirname "$0")" || exit 1
DIR=$(pwd)
PORT=29070 SLOTS=16 PUBLIC=1 MAP=mp/ffa3 RESTART_HOUR=5
[ -f data/server.conf ] && { tr -d '\r' < data/server.conf | grep '^[A-Z_]*=' > data/.conf; . ./data/.conf; rm -f data/.conf; }
[ "$PUBLIC" = 0 ] && DED=1 || DED=2
BIN=./openjkded.x86_64

miss() { echo "Falta / Missing: $1" >&2; MISS=1; }
MISS=
[ -f "$BIN" ] || miss "openjkded.x86_64  (OpenJK-linux-x86_64.tar.gz, github.com/JACoders/OpenJK/releases)"
for n in 0 1 2 3; do
	[ -f "base/assets$n.pk3" ] || miss "base/assets$n.pk3  (do seu jogo, GameData/base / from your own game, GameData/base)"
done
[ -f resolve/jampgamex86_64.so ] || miss "resolve/jampgamex86_64.so  (a pasta resolve do mod / the mod's resolve folder)"
[ -z "$MISS" ] || exit 1
chmod +x "$BIN" 2>/dev/null

# copia do dia: contas, punicoes, registros e ajustes; ficam as 14 ultimas
backup() {
	B="data/backup/$(date +%Y-%m-%d)"
	[ -d "$B" ] && return
	mkdir -p "$B"
	cp -p data/server.conf data/resolve/*.cfg data/resolve/rs_accounts.txt data/resolve/rs_penalties.txt \
		data/resolve/rs_reports.txt data/resolve/rs_rotation.txt data/resolve/rs_admin.log "$B/" 2>/dev/null
	ls -d data/backup/????-??-?? | sort -r | tail -n +15 | while read -r old; do rm -rf "$old"; done
}
# registros grandes viram .old
trim() {
	for f in data/resolve/games.log data/resolve/rs_admin.log; do
		[ -f "$f" ] && [ "$(wc -c < "$f")" -gt 20000000 ] && mv -f "$f" "$f.old"
	done
}

# sem janela (servico do sistema): os comandos entram por data/console
#   echo "status" > data/console
if [ ! -t 0 ]; then
	[ -p data/console ] || { rm -f data/console; mkfifo -m 600 data/console; }
	exec < /dev/null
	exec 0<> data/console
fi

STOP=
trap 'STOP=1' INT TERM HUP
FAST=0
while [ -z "$STOP" ]; do
	backup
	trim
	T=$(date +%s)
	"$BIN" +set dedicated "$DED" +set fs_basepath "$DIR" +set fs_homepath "$DIR/data" +set fs_game resolve \
		+set net_port "$PORT" +set sv_maxclients "$SLOTS" +set rs_restartHour "$RESTART_HOUR" \
		+exec server.cfg +map "$MAP"
	CODE=$?
	[ -z "$STOP" ] || break
	# caiu logo depois de abrir: espera mais, para nao ficar batendo na mesma pedra
	if [ $(($(date +%s) - T)) -lt 30 ]; then FAST=$((FAST + 1)); else FAST=0; fi
	[ $FAST -ge 5 ] && W=60 || W=5
	echo "$(date '+%Y-%m-%d %H:%M:%S') fechou/closed ($CODE)" >> data/restarts.log
	echo "O servidor fechou (codigo $CODE). Reabre em ${W} s; Ctrl+C para nao reabrir."
	echo "The server closed (code $CODE). Reopening in ${W} s; Ctrl+C to stop."
	sleep $W
done
echo "Servidor fechado. / Server closed."
