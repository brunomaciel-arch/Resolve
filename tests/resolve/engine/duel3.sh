# tres jogadores: A (ojk, servidor) duela com B (ejk); C (jof) assiste e tenta atrapalhar
cd /home/claude; sh gd/mk.sh
common='unbindall
bind w +forward
bind mouse1 +attack
bind mouse3 +rs_block
bind k kill
bind j "team free"
bind v viewpos
bind e engage_duel
bind / quit
cg_thirdperson 1
con_notifytime -1
g_forcerespawn 0
g_saberDamageScale 1
sv_floodProtect 0
rs_hudDuel 1
seta rs_msgEnter "oi, cheguei"
seta rs_msgDuelStart "valendo, {nome}"
seta rs_msgDuelWin "boa luta, {nome}!"
seta rs_msgDuelLose "mereceu, {nome}"
'
printf '%s' "$common" > newmod/a.cfg; cat >> newmod/a.cfg <<'X'
ui_rsLang pt
bind 1 "setviewpos -3080 112 -40 0"
bind 2 "setviewpos -3080 112 -40 0"
X
printf '%s' "$common" > newmod/b.cfg; cat >> newmod/b.cfg <<'X'
ui_rsLang pt
bind 1 "setviewpos -2880 112 -40 180"
bind 2 "setviewpos -2880 112 -40 180"
X
printf '%s' "$common" > newmod/c.cfg; cat >> newmod/c.cfg <<'X'
ui_rsLang en
bind 1 "setviewpos -2970 260 -40 270"
bind 2 "setviewpos -3080 112 -40 0"
bind 5 "rs_duelView 1"
bind 6 "rs_duelView 2"
bind 7 "rs_duelView 0"
X
export RW=800 RH=450
python3 -c "import time;print(int(time.time())+${T:-75})" > /tmp/T0
(ESC=9 KEYS=/home/claude/k3a.sh sh gd/run.sh ojk /home/claude/newmod 145 +set sv_pure 0 +set com_maxfps 15 +set net_port 29070 +set saber1 Kyle +set saber2 none +set name Ana +devmap t1 +exec a.cfg) &
sleep 14
(ESC=16 KEYS=/home/claude/k3b.sh sh gd/run.sh ejk /home/claude/newmod 131 +set fs_globalcfg 0 +set com_maxfps 15 +set net_port 29071 +set saber1 Kyle +set saber2 none +set name Beto +connect 127.0.0.1:29070 +exec b.cfg) &
sleep 9
(ESC=16 KEYS=/home/claude/k3c.sh sh gd/run.sh jof /home/claude/newmod 122 +set fs_globalcfg 0 +set com_maxfps 15 +set net_port 29072 +set saber1 Kyle +set saber2 none +set name Caio +connect 127.0.0.1:29070 +exec c.cfg) &
wait
