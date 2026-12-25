# 1.3.0: A (ojk) faz o perfeito e contra-ataca; B (ejk) metralha o bloqueio com o braço para trás. PB=0/1 = rs_pbOpen
cd /home/claude; sh gd/mk.sh
common='unbindall
bind w +forward
bind mouse1 +attack
bind mouse2 +rs_block
bind 8 "rs_debug;g_saberDamageScale;rs_pbWindow;rs_enable;viewpos"
bind k kill
bind j "team free"
bind v viewpos
bind e engage_duel
bind x +rs_grapple
bind / quit
cg_thirdperson 1
con_notifytime -1
g_saberDamageScale 0.4
rs_autoHolster 0
'
printf '%s' "$common" > newmod/a.cfg; cat >> newmod/a.cfg <<X
rs_debug 1
rs_pbWindow 2000
rs_blockNormalMax 9000
rs_pbOpen ${PB:-1}
rs_duelCalm 0
bind 1 "setviewpos -3080 112 -40 0"
bind 0 god
X
printf '%s' "$common" > newmod/b.cfg; cat >> newmod/b.cfg <<'X'
bind 1 "setviewpos -2880 112 -40 180"
bind 2 "setviewpos -2300 112 -40 180"
seta rs_duelGlow 0
X
export RW=800 RH=450
python3 -c "import time;print(int(time.time())+75)" > /tmp/T0
(ESC=9 KEYS=/home/claude/kpa.sh sh gd/run.sh ojk /home/claude/newmod ${T:-135} +set sv_pure 0 +set com_maxfps 30 +set net_port 29070 +set saber1 Kyle +set saber2 none +set name Ana +devmap t1 +exec a.cfg > /tmp/pa.log 2>&1) &
sleep 14
(ESC=16 KEYS=/home/claude/kpb.sh sh gd/run.sh ${CE:-ejk} /home/claude/newmod ${T:-121} +set fs_globalcfg 0 +set com_maxfps 30 +set net_port 29071 +set saber1 Kyle +set saber2 none +set name Beto +connect 127.0.0.1:29070 +exec b.cfg > /tmp/gb.log 2>&1) &
wait
