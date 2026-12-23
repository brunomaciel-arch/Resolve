OFF="-DCMAKE_BUILD_TYPE=RelWithDebInfo -DBuildMPGame=OFF -DBuildMPCGame=OFF -DBuildMPUI=OFF -DBuildDiscordRichPresence=OFF -DBuildPortableVersion=OFF -DBuildTests=OFF"
cd /home/claude/engines
cmake -S ../ref/EternalJK -B ejk $OFF -DBuildMPDed=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5 > ejk.cfg.log 2>&1
cmake -S ../jedioffreedom/jof_ejk -B jof $OFF -DBuildMPDed=OFF -DBuildMPRdVulkan=OFF -DBuildMPRend2=OFF > jof.cfg.log 2>&1
cmake -S ../OpenJK -B ojk $OFF -DBuildMPDed=OFF -DBuildSPEngine=OFF -DBuildSPGame=OFF -DBuildSPRdVanilla=OFF -DBuildJK2SPEngine=OFF -DBuildJK2SPGame=OFF -DBuildJK2SPRdVanilla=OFF -DBuildMPRend2=OFF > ojk.cfg.log 2>&1
for e in ojk ejk jof; do cmake --build $e -j2 -- -k > $e.log 2>&1; echo "$e exit $?" >> result.txt; done
