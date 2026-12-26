# contagem: B (ejk) golpeia muitas vezes, A (ojk) segura a guarda: cada golpe que encosta tem de custar Postura
# LIB=pasta com os .so (padrão: build atual); STYLE = teclas de estilo que B aperta antes
cd /home/claude; sh gd/mk.sh; [ -n "$LIB" ] && cp $LIB/*x86_64.so newmod/
common='unbindall
bind w +forward
bind mouse1 +attack
bind mouse2 +rs_block
bind mouse3 +altattack
bind t +altattack
bind j "team free"
bind g "give all"
bind 3 "weapon 3"
bind 5 "weapon 6"
bind l saberAttackCycle
bind a +moveleft
bind d +moveright
bind k "saber_throw"
bind / quit
cg_thirdperson 1
con_notifytime -1
g_saberDamageScale 1
g_debugDamage 1
'
printf '%s' "$common" > newmod/a.cfg; cat >> newmod/a.cfg <<X
rs_debug ${DBG:-2}
rs_pbWindow ${PBW:-150}
rs_blockNormalMax 2000
rs_heavyNormalMax 3000
rs_blockNormalPosture 15
rs_heavyGuardPosture 50
rs_postureDecay 3
rs_blockNormalPosture 0
sv_fps ${FPS:-20}
bind 1 "setviewpos -3080 120 -40 0"
bind g "give health 999"
$ACFG
X
printf '%s' "$common" > newmod/b.cfg; echo 'bind 1 "setviewpos -2650 118 -40 181"' >> newmod/b.cfg
export RW=480 RH=270
python3 -c "import time;print(int(time.time())+72)" > /tmp/T0
(ESC=9 KEYS=/home/claude/kdash.sh sh gd/run.sh ojk /home/claude/newmod 150 +set sv_pure 0 +set com_maxfps 60 +set net_port 29070 +set saber1 Kyle +set saber2 none +set forcepowers 7-1-0300000000000003${SD}3 +set name Ana +devmap t1 +exec a.cfg > /dev/null 2>&1) &
sleep 14
(ESC=16 KEYS=/home/claude/kgsh.sh sh gd/run.sh ejk /home/claude/newmod 136 +set fs_globalcfg 0 +set com_maxfps 60 +set net_port 29071 +set saber1 ${S1:-Kyle} +set saber2 ${S2:-none} +set forcepowers 7-1-030000000000000333 $BX +set name Beto +connect 127.0.0.1:29070 +exec b.cfg > /dev/null 2>&1) &
wait
sed 's/\^[0-9]//g' gd/ojk/out.txt | grep -a "RESOLVE\|client:\|TMP" | cut -c12-220 > /tmp/dd_$OUT.log
