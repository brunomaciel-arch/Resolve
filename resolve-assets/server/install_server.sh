#!/bin/sh
# RESOLVE - instala o servidor num VPS com Ubuntu (22.04 ou mais novo) ou Debian (12 ou mais novo)
# RESOLVE - installs the server on a VPS running Ubuntu (22.04 or newer) or Debian (12 or newer)
#   sudo sh install_server.sh        pode rodar de novo quando quiser / safe to run again
set -e
cd "$(dirname "$0")"
KIT=$(pwd)
HOMEDIR=${RESOLVE_DIR:-/home/jka/server}
SVC=resolve-server

[ "$(id -u)" = 0 ] || { echo "Rode como root / Run as root:  sudo sh install_server.sh" >&2; exit 1; }
command -v apt-get > /dev/null || { echo "So Ubuntu e Debian / Ubuntu and Debian only" >&2; exit 1; }
[ "$(uname -m)" = x86_64 ] || { echo "So processadores x86_64; ARM nao serve / x86_64 only; ARM does not work" >&2; exit 1; }

L=$RESOLVE_LANG
if [ -z "$L" ]; then
	printf '1) Portugues   2) English   [1]: '
	read -r L || L=1
	[ "$L" = 2 ] && L=en || L=pt
fi
say() { if [ "$L" = en ]; then printf '%s\n' "$2"; else printf '%s\n' "$1"; fi; }
step() { echo; say "== $1" "== $2"; }

step "1/5 Programas do sistema" "1/5 System packages"
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq curl ca-certificates tar unzip zlib1g libstdc++6 > /dev/null

step "2/5 Usuario e pasta ($HOMEDIR)" "2/5 User and folder ($HOMEDIR)"
# o servidor roda num usuario proprio, sem senha: se um dia alguem o invadir, nao tem a maquina inteira
id jka > /dev/null 2>&1 || useradd -m -s /bin/bash jka
mkdir -p "$HOMEDIR/base" "$HOMEDIR/data/resolve"

step "3/5 OpenJK e Resolve" "3/5 OpenJK and Resolve"
if [ ! -f "$HOMEDIR/openjkded.x86_64" ]; then
	TMP=$(mktemp -d)
	curl -fL --retry 3 --progress-bar -o "$TMP/o.tar.gz" https://github.com/JACoders/OpenJK/releases/download/latest/OpenJK-linux-x86_64.tar.gz
	tar -C "$TMP" -xzf "$TMP/o.tar.gz"
	cp "$TMP/openjkded.x86_64" "$HOMEDIR/"
	rm -rf "$TMP"
fi
chmod 755 "$HOMEDIR/openjkded.x86_64"
if ldd "$HOMEDIR/openjkded.x86_64" 2>&1 | grep -q 'not found'; then
	ldd "$HOMEDIR/openjkded.x86_64" 2>&1 | grep 'not found' >&2
	say "Este sistema e antigo demais para o OpenJK. Use o Ubuntu 24.04." "This system is too old for OpenJK. Use Ubuntu 24.04."
	exit 1
fi
if [ "$KIT" != "$HOMEDIR" ]; then
	[ -f "$KIT/../resolve/jampgamex86_64.so" ] || { say "Rode dentro da pasta server do zip do Resolve, sem tira-la de la." "Run it inside the server folder of the Resolve zip, without moving it out."; exit 1; }
	rm -rf "$HOMEDIR/resolve"
	cp -r "$KIT/../resolve" "$HOMEDIR/resolve"
	for f in start_server.sh update_server.sh install_server.sh LEIAME_SERVIDOR.txt README_SERVER.txt; do
		tr -d '\r' < "$KIT/$f" > "$HOMEDIR/$f"
	done
	# contas e ajustes que ja existem ficam como estao
	for f in server.conf resolve/server.cfg resolve/rs_rotation.txt; do
		[ -f "$HOMEDIR/data/$f" ] || tr -d '\r' < "$KIT/data/$f" > "$HOMEDIR/data/$f"
	done
	[ "$L" = en ] && sed -i 's/^set rs_lang "pt"/set rs_lang "en"/' "$HOMEDIR/data/resolve/server.cfg"
fi
chmod 755 "$HOMEDIR"/*.sh
chown -R jka:jka "$HOMEDIR"
PORT=$(sed -n 's/^PORT=\([0-9]*\).*/\1/p' "$HOMEDIR/data/server.conf")
PORT=${PORT:-29070}
IP=$(curl -fsS -m 8 https://api.ipify.org 2> /dev/null || hostname -I | awk '{print $1}')

step "4/5 Arquivos do jogo" "4/5 Game files"
MISS=
for n in 0 1 2 3; do
	if [ -f "/tmp/assets$n.pk3" ]; then
		# um envio pela metade nao abre como zip
		if unzip -tqq "/tmp/assets$n.pk3" > /dev/null 2>&1; then
			mv -f "/tmp/assets$n.pk3" "$HOMEDIR/base/"
			chown jka:jka "$HOMEDIR/base/assets$n.pk3"
		else
			say "assets$n.pk3 chegou incompleto: envie de novo." "assets$n.pk3 arrived incomplete: send it again."
		fi
	fi
done
for n in 0 1 2 3; do [ -f "$HOMEDIR/base/assets$n.pk3" ] || MISS="$MISS assets$n.pk3"; done
if [ -n "$MISS" ]; then
	say "Faltam:$MISS" "Missing:$MISS"
	say "Eles vem do SEU jogo e nao podem vir no pacote. No seu PC, abra a pasta GameData\\base," \
		"They come from YOUR game and cannot ship in this package. On your PC, open the folder GameData\\base,"
	say "clique na barra de endereco, digite cmd, Enter, e cole:" \
		"click the address bar, type cmd, press Enter, and paste:"
	echo
	echo "    scp assets0.pk3 assets1.pk3 assets2.pk3 assets3.pk3 ${SUDO_USER:-root}@$IP:/tmp/"
	echo
	say "Quando terminar, volte aqui e rode este script de novo." "When it finishes, come back and run this script again."
	exit 0
fi

step "5/5 Servico e firewall" "5/5 Service and firewall"
cat > /etc/systemd/system/$SVC.service <<U
[Unit]
Description=Resolve - Jedi Academy dedicated server
After=network-online.target
Wants=network-online.target

[Service]
User=jka
WorkingDirectory=$HOMEDIR
ExecStart=/bin/sh $HOMEDIR/start_server.sh
Restart=always
RestartSec=5
TimeoutStopSec=20
NoNewPrivileges=true
PrivateTmp=true
ProtectSystem=full

[Install]
WantedBy=multi-user.target
U
if command -v ufw > /dev/null && ufw status | grep -q '^Status: active'; then
	ufw allow "$PORT/udp" > /dev/null
fi
if [ ! -d /run/systemd/system ]; then
	say "Sem systemd aqui: abra com  sh $HOMEDIR/start_server.sh" "No systemd here: open it with  sh $HOMEDIR/start_server.sh"
	exit 0
fi
systemctl daemon-reload
systemctl enable -q $SVC
systemctl stop $SVC
CODEF="$HOMEDIR/data/resolve/rs_owner_code.txt"
rm -f "$CODEF"	# o de uma abertura anterior ja nao vale
systemctl start $SVC

for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
	[ ! -s "$CODEF" ] || break
	sleep 1
done
echo
if ! systemctl is-active -q $SVC; then
	journalctl -u $SVC -n 20 --no-pager
	say "O servidor nao abriu; o motivo esta acima." "The server did not open; the reason is above."
	exit 1
fi
say "PRONTO. No jogo, com o Resolve, abra o console (Shift + tecla acima do Tab):" \
	"DONE. In the game, with Resolve, open the console (Shift + the key above Tab):"
echo
echo "    /connect $IP:$PORT"
if [ -s "$CODEF" ]; then
	echo "    /rs_code $(tr -d '\r\n' < "$CODEF") <$(say conta account)> <$(say senha password)>"
	echo
	say "O segundo comando cria a SUA conta, de dono. O codigo vale uma vez so: nao mostre a ninguem." \
		"The second command creates YOUR account, the owner. The code works only once: do not show it to anyone."
fi
echo
say "Ver a janela do servidor:  journalctl -fu $SVC" "See the server window:   journalctl -fu $SVC"
say "Fechar, abrir, reabrir:    systemctl stop|start|restart $SVC" "Stop, start, restart:    systemctl stop|start|restart $SVC"
say "Comando na janela:         echo 'status' > $HOMEDIR/data/console" "Command in the window:   echo 'status' > $HOMEDIR/data/console"
say "Atualizar o mod:           sh $HOMEDIR/update_server.sh" "Update the mod:          sh $HOMEDIR/update_server.sh"
