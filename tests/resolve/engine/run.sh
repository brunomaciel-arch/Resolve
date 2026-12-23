# run.sh motor(ojk|ejk|jof) pasta_do_mod segundos [args...]
e=$1; mod=$2; t=$3; shift 3
d=/home/claude/gd/$e; rm -rf $d/resolve $d/home; cp -r $mod $d/resolve; mkdir -p $d/home
cd $d; bin=./openjk.x86_64; [ $e = ojk ] || bin=./eternaljk.x86_64
export LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy
xvfb-run -a -s "-screen 0 1280x720x24" timeout -s KILL $t sh ../inner.sh $bin +set fs_basepath $d +set fs_homepath $d/home +set fs_game resolve "$@" +set r_fullscreen 0 +set r_mode -1 +set r_customwidth 1280 +set r_customheight 720 +set s_initsound 1 +set s_UseOpenAL 0 +set com_introplayed 1 +set developer ${DEV:-0} > $d/out.txt 2>&1
echo "exit $?"
