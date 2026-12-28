# vid.sh nome contato(0/1) demo segundos
cd /home/claude/eng; sh mk.sh; mkdir -p newmod/demos; cp $3 newmod/demos/luta.dm_26
printf 'wait 2\nvideo saida\n' > newmod/v.cfg
ESC=9999 timeout 900 sh gd/run.sh $1 $4 +set com_maxfps 0 +set cg_draw2d 0 +set con_notifytime -1 +set rs_shake 0 +set rs_contactDebug 4 +set rs_contact $2 +set cl_aviFrameRate 60 +set cl_aviMotionJpeg 1 +set nextdemo quit +demo luta +exec v.cfg
ls -la gd/$1/home/resolve/videos
