# combo.sh motor main pair saber1 comboN(0=padrão)
cd /home/claude; sh gd/mk.sh
cat > newmod/t.cfg <<EOF
wait 60
team free
wait 60
give all
rs_debug 2
rs_autoparry 0
wait 300
+attack
+forward
wait 200
-forward
+moveleft
wait 200
-moveleft
+moveright
wait 200
-moveright
+back
+moveleft
wait 300
-attack
wait 60
screenshot a
wait 5
quit
EOF
(cd fake && rm -f ../gd/base/zfake.pk3 && zip -qr ../gd/base/zfake.pk3 .)
sh gd/run.sh $1 /home/claude/newmod 90 +set fs_globalcfg 0 +set sv_pure 0 +set com_maxfps 60 +set rs_styleMain $2 +set rs_stylePair $3 +set saber1 $4 $5 $6 $7 $8 $9 +devmap t1 +exec t.cfg
