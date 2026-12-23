# hol.sh motor saber1 saber2 cfgextra
cd /home/claude; sh gd/mk.sh
cat > newmod/t.cfg <<EOF
wait 500
team free
wait 60
give all
wait 30
weapon 3
cg_thirdpersonrange 70
cg_thirdpersonvertoffset -22
cg_thirdpersonpitchoffset 0
cg_draw2d 0
cg_thirdperson 1
r_fullbright 0
wait 100
cg_thirdpersonangle 0
wait 20
screenshot h0
wait 3
cg_thirdpersonangle 90
wait 20
screenshot h1
wait 3
cg_thirdpersonangle 180
wait 20
screenshot h2
wait 3
cg_thirdpersonangle 270
wait 20
screenshot h3
wait 3
$4
quit
EOF
(cd fake && rm -f ../gd/base/zfake.pk3 && zip -qr ../gd/base/zfake.pk3 .)
sh gd/run.sh $1 /home/claude/newmod 90 +set fs_globalcfg 0 +set sv_pure 0 +set com_maxfps 60 +set saber1 $2 +set saber2 $3 +set g_gravity 800 $5 $6 $7 $8 $9 +devmap t1 +exec t.cfg
