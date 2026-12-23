cd /home/claude; sh gd/mk.sh; (cd fake && rm -f ../gd/base/zfake.pk3 && zip -qr ../gd/base/zfake.pk3 .)
cat > newmod/host.cfg <<EOF
wait 500
team free
wait 60
give all
wait 30
weapon 3
cg_draw2d 0
cg_thirdperson 1
cg_thirdpersonrange 420
cg_thirdpersonpitchoffset 35
wait 1500
screenshot h1
wait 700
screenshot h2
wait 500
screenshot h0
wait 5
status
wait 5
quit
EOF
for c in "ejk 4 1 180" "jof 5 3 0"; do set -- $c; cat > newmod/c_$1.cfg <<EOF
wait 500
team free
wait 60
give all
cg_draw2d 1
cg_thirdpersonrange 130
wait 200
$( [ $1 = ejk ] && echo "weapon 3" || printf '+attack\n+moveleft\nwait 200\n-attack\n-moveleft' )
wait 60
screenshot c1
wait 3000
quit
EOF
done
sed -i 's/^rm -rf//' /dev/null
(ESC=9 sh gd/run.sh ojk /home/claude/newmod 170 +set sv_pure 0 +set com_maxfps 40 +set net_port 29070 +set rs_debug 2 +set saber1 Kyle +set saber2 none +set name Servidor +devmap t1 +exec host.cfg) &
sleep 14
(ESC=12 sh gd/run.sh ejk /home/claude/newmod 140 +set fs_globalcfg 0 +set com_maxfps 40 +set net_port 29071 +set rs_styleMain 4 +set rs_stylePair 1 +set saber1 Kyle +set saber2 Kyle +set name Eternal +connect 127.0.0.1:29070 +exec c_ejk.cfg) &
(ESC=12 sh gd/run.sh jof /home/claude/newmod 140 +set fs_globalcfg 0 +set com_maxfps 40 +set net_port 29072 +set rs_styleMain 5 +set rs_stylePair 3 +set saber1 Kyle +set saber2 none +set name JoF +connect 127.0.0.1:29070 +exec c_jof.cfg) &
wait
