cd /home/claude; sh gd/mk.sh
cat > newmod/t.cfg <<EOF
unbindall
bind 1 "weapon 1"
bind mouse1 +attack
bind v +rs_block
bind / quit
bind w +forward
bind k kill
bind escape togglemenu
wait 500
team free
wait 60
cg_thirdpersonrange 80
cg_thirdpersonvertoffset -10
cg_thirdpersonpitchoffset 0
cg_thirdperson 1
cg_thirdpersonangle ${ANG:-0}
rs_debug 2
EOF
(cd fake && rm -f ../gd/base/zfake.pk3 && zip -qr ../gd/base/zfake.pk3 .)
KEYS=/home/claude/${K:-keys_hold.sh} sh gd/run.sh $1 /home/claude/newmod 90 +set fs_globalcfg 0 +set sv_pure 0 +set com_maxfps 60 +set in_mouse 1 +set saber1 $2 +set saber2 $3 +devmap t1 +exec t.cfg
