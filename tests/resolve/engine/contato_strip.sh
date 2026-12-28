# strip.sh saida quadros...
o=$1; shift; rm -f /tmp/fr/*
for f in $@; do for v in vb va; do ffmpeg -v error -y -i gd/$v/home/resolve/videos/saida.avi -an -vf "select=between(n\,$((f-4))\,$((f+13))),select=not(mod(n\,3)),crop=360:300:140:10,scale=300:-1,tile=6x1" -fps_mode passthrough -frames:v 1 /tmp/fr/$(printf %05d $f)_$v.png; done; done
convert $(for f in $@; do p=/tmp/fr/$(printf %05d $f); echo ${p}_vb.png ${p}_va.png; done) -append $o
