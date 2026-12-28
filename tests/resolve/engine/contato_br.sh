# br.sh modo : roda bots com rs_contactDebug = modo
sed "s/rs_contactdebug .*/rs_contactdebug $1/" /tmp/bots.cfg > /tmp/b2.cfg
X="+set g_weaponDisable 524279 $X" CFG=/tmp/b2.cfg T=${T:-140} sh t1.sh 1 >/dev/null; sed 's/\^[0-9]//g' gd/a/out.txt | grep -a "contato:\|fault" | cut -c21-230
