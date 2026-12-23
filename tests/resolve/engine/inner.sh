"$@" &
p=$!
( sleep ${ESC:-9}; xdotool key Escape; sleep 1; [ -n "$ESC2" ] && xdotool key Escape ) &
[ -n "$KEYS" ] && ( sh $KEYS ) &
wait $p
