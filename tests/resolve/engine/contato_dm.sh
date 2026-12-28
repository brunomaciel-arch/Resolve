# dm.sh modo nome : toca a demo com rs_contactDebug = modo
cd /home/claude/eng; sh mk.sh; mkdir -p newmod/demos; cp ${DEMO:-/tmp/luta.dm_26} newmod/demos/luta.dm_26
ESC=9999 timeout 300 sh gd/run.sh $2 ${T:-170} +set com_maxfps ${FPS:-125} +set cg_draw2d 0 +set rs_contactDebug $1 +set rs_contact ${C:-1} +set nextdemo quit $X +demo luta
sed 's/\^[0-9]//g' gd/$2/out.txt | grep -a "contato:" | cut -c21-230
