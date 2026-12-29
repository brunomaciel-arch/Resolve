RESOLVE 1.3.5 - timed saber combat for Jedi Academy
(OpenJK and EternalJK)
===================================================
An SDG project.                            (Portugues: LEIAME.txt)

Resolve replaces Jedi Academy multiplayer's automatic blocking with
TIMED blocking: you hold the block key, and the closer to the hit you
pressed it, the better the defense. Stamina is replaced by POSTURE,
Sekiro style: only the defender fills the bar, and a full bar breaks the
guard. Bots and saber NPCs also block with timing, each at its own skill.
The whole interface (menus, loading screens, HUD) is new, in English and
Portuguese.


REQUIREMENTS
------------
- Jedi Knight: Jedi Academy (Steam or CD).
- 64-bit OpenJK, a recent build (tested with the December 2026 one):
  https://github.com/JACoders/OpenJK/releases
  On Windows, get the file with "windows" and "x86_64" in its name.
  The 32-bit (x86) build will NOT load this mod.
  OR 64-bit EternalJK (tested with the November 2026 Jedi of Freedom one):
  https://github.com/JediofFreedom/JoF_EJK/releases
- Online: the server and the players all need Resolve. OpenJK and EternalJK
  players can play together.


INSTALL (WINDOWS)
-----------------
1. Find the game's GameData folder. On Steam: right-click the game >
   Manage > Browse local files > open GameData.
2. Extract OpenJK into GameData (openjk.x86_64.exe sits next to the
   original jamp.exe).
3. Copy the whole "resolve" folder into GameData.
   Result: GameData\resolve\jampgamex86_64.dll (and the other files).
4. Copy Resolve.exe into GameData, next to openjk.x86_64.exe.
5. Start the game with Resolve.exe (make a shortcut or pin it to the
   taskbar). It opens OpenJK straight into the mod.
   Without Resolve.exe: a shortcut to openjk.x86_64.exe with
   +set fs_game resolve at the end of the Target field.
   WITH ETERNALJK: Resolve.exe opens it too (eternaljk.x86_64.exe). If both
   are in the folder it asks once which one to use; hold Shift while opening
   it to change, or use Resolve.exe -openjk / -eternaljk. Without
   Resolve.exe the shortcut needs
   +set fs_game resolve +set fs_globalcfg 0
   because EternalJK ignores the mod folder otherwise. Only its engine is
   used: EternalJK's own menus, HUD and features do not show up here.
6. First time: main menu > Settings > Keys, RESOLVE tab, "Use recommended
   keys" (block on the right mouse button, alt attack on the wheel,
   kick on X if it is free, Resolve menu on F7).

YOUR SETTINGS: GameData\resolve\resolve.cfg keeps your keys, video, sound and
mod options in one file, the same for OpenJK and EternalJK, as long as you
start with Resolve.exe. Your changes go into it when you quit the game.
- Edit it with the game closed. The latest change wins.
- To put the mod back to its defaults, delete only the lines of the RESOLVE
  part: keys, video and sound stay.
- To play on another PC, copy the file into its "resolve" folder. Passwords
  are left out.
- The settings each engine had before stay in openjk_antes.cfg or
  eternaljk_antes.cfg, next to its own file.
- UPDATING: copy the new files over the old ones. Do not delete the folder.

The game window shows OpenJK's name and icon: that comes from the engine,
which the mod does not change. The .so files are for Linux; Windows
ignores them.

INSTALL (LINUX): the "resolve" folder next to OpenJK's "base" folder, and
the executable started with +set fs_game resolve. The .dll files can stay.

SCREEN: Settings > Display has full screen, borderless full screen and
window, and the resolution. Press Apply.
Or, in the console (~ key), type /rs_tela to use your desktop
resolution, or /rs_tela 1920 1080 for any size. If the picture looks
blurry: /rs_tela nitida (textures and filters at maximum) or
/rs_tela janela (borderless window the size of the screen).
/rs_tela info shows the real size the game is drawing at.
SCREENSHOTS: /bind F11 screenshot, or Settings > Keys > RESOLVE. Works with a
menu open too. Saved in Documents\My Games\OpenJK\resolve\screenshots (with
EternalJK, EternalJK instead of OpenJK).


HOW BLOCKING WORKS
------------------
- Standing or walking, the saber is held low. The fighting stance only
  shows when you attack or hold block.
- Without holding block, nobody blocks anything (you, bots and NPCs).
- While guarding, the saber FOLLOWS the incoming swing on its own, and
  aiming does not matter: every swing from the front or the sides (240
  degrees) is defended. Hits from behind always land.
- The result depends on how long block was held when the swing arrived:
      up to 150 ms .... PERFECT: no damage. Your posture only goes +3;
                        the attacker's goes +20 and he cannot attack or
                        guard for 1.2 s (with one saber or two).
      up to 2 s ....... BLOCK: no damage, your posture +15.
      over 2 s ........ POOR: 25% of the damage gets through, posture +40.
      key released .... NO BLOCK: full damage.
- Anti-spam: releasing and pressing again within 0.4 s, after a guard that
  blocked nothing, does not renew it: its time goes on, with no perfect
  (/rs_guardResume). If it blocked a saber blow, perfect or normal, press
  again at once: a fresh guard, perfect included (/rs_guardFree).
- COUNTER: after a perfect, your next hit within 0.6 s deals 25% more.
  Releasing block in the middle of a parry frees your attack at once.
- QUICK ATTACK: while guarding, press attack and hold both (a yellow
  diamond shows above the ring). Release BLOCK while still holding
  attack: the swing comes out at once, without the wind-up. Costs 10
  posture.
- DISARM: a perfect against someone above 80 posture knocks their saber
  away for 3 s.
- HEAVY GUARD: guarding while walking with the walk key, blocks fill half the
  posture, "block" lasts up to 3 s and "poor" lets only 12.5% through.
- RUNNING IN GUARD: running with the guard up slows you to a walk, but it is a
  normal guard. Only the walk key gives the heavy guard (/rs_heavyStill 1 =
  standing still too, as before 1.3.2).
- SWINGBLOCK (as in MB2): hold block during your swing and the guard
  comes up on its own the moment the swing ends, no new press needed.
  Meanwhile, kicks and punches from the front do not get through (as in
  guard). With block held the swing does not chain into the next one: to
  chain, release block for an instant. Does not work while jumping or
  airborne. After taking a perfect, the guard only comes up once the
  stagger ends.
- INTERRUPT and CLASH: getting hit mid-swing cancels your swing; two
  swings that meet cancel each other and cost 10 posture each.
- SPECIAL MOVES (lunge, kata, jumping attacks) go through the guard, but
  add +20 posture to the user and leave them open for 1 s.
- FEINT: during a swing, up to 85% of it, the saber toggle key
  ("weapon 1", usually key 1) cancels the attack. The time depends on the
  style: about 0.2 s with Tavion, 0.75 s with Strong (/rs_feintLimit).
  Between two chained swings it always works. Feints in a row cost 4, 8, 12,
  16... of your posture, back to 4 after 3 s without one (/rs_feintPosture,
  /rs_feintReset). The first swing within 1 s after a feint, if blocked,
  adds 5 more posture to the defender (/rs_feintBonus).
- SAME DIRECTION: swings in a row in the same direction press less: 15, 12,
  9, 6 (heavy guard: 7, 6, 4, 3). Changing direction, or 3 s without
  swinging, goes back to 15 (/rs_repeatDrop, /rs_repeatMin, /rs_repeatReset).
- KICK: its own key, in every saber style, with free hands and with a gun.
  No key by default: Settings > Keys > RESOLVE > Kick (suggestion: X), or
  /bind x +rs_kick. It goes the way you are moving; standing, forward.
      just took your perfect ... +15 posture and falls
      special-move opening ..... +5 and falls
      80 posture or more ....... +5 and falls
      posture already broken ... falls
      none of these ............ +5 and a light nudge
      guard or swingblock ...... stops the kick, +5 (half in heavy guard)
  If the kick fills the bar, the posture breaks as usual, with no fall. After
  your perfect it is a choice: attacking deals 25% more damage, kicking adds
  posture. Kicking lowers your own guard. 5 s between kicks, even if they
  miss (/rs_kickWait). Whoever falls from a kick can roll away, in any
  direction, after 0.4 s (/rs_kickRoll). /rs_kick 0 = only the staff kicks,
  as in JKA.
- AGAINST SOMEONE ON THE GROUND: forward + attack near them is JKA's own
  strike. It costs no posture and leaves no opening (/rs_stabFree).
- STAFF THROW: the alternate attack throws the staff too. Both blades stay
  lit, but only one deals damage in flight, as with a single saber
  (/rs_throwOneBlade 0 = both).
- THE GUARD STOPS KICKS AND PUNCHES from the front, with no damage or push,
  but costs +5 posture (half in heavy guard). Swingblock stops them too.


POSTURE
-------
- Starts at 0 and goes up to 100. Only DEFENDING fills it; attacking is
  free, and body hits take health without touching posture.
- It drains on its own 3 s after the last rise, 5 points per second (faster in
  guard, standing or walking slowly, slower while running, attacking or low on
  health).
- Full bar = POSTURE BROKEN: the saber is thrown up and you are open for
  1.5 s, unable to block, attack or use the Force. The first hit in that
  time deals 50% more (DECISIVE BLOW). The blow that breaks you shoves you to
  the side it was going; 0.6 s later you can walk again, slowly, and try to
  get away (/rs_breakPush 200, /rs_breakMove 600, /rs_breakMoveSpeed 70).
- The bar STAYS FULL after the break (/rs_breakPosture 100; 0 = empties, as
  before). 1 s after the break it starts to drain, 15 points per second, even
  while you run or are wounded; swinging halves that (/rs_breakDelay 1000,
  /rs_breakDecay 15, /rs_breakDecaySwing 50). If you are attacked again, or
  your own swing is blocked, it freezes where it was until 3 s go by without
  either (/rs_breakBlocked 1). With a full bar any gain breaks you again, except your own
  perfect block, on sabers or shots (/rs_pbSafe 1).
- On a block, the two blades meet: the swing stops for an instant, the
  sparks and the sound come from where they cross, and the body gives way.
  Only what you see and hear changes (/rs_contact 0 = as before;
  /rs_contactStop, /rs_contactBody).
- The view shakes with every block, more as the bar fills. From 80 on the
  saber hums unevenly, a low beat speeds up and the bar flickers.
- After a perfect block the blade goes white, a ring closes while your counter
  deals extra damage, and each one in a row sounds a note higher.
  Everything is optional in F7 > Guard and Posture (/rs_shake 0 = no shake).
- Force Push and Pull only knock down someone at 80+ posture.
- SABER DEFENSE 3 BLOCKS LIGHTNING: face it with the guard up, or in a
  swingblock, and it deals no damage. It spends 10 Force points per second;
  with no Force left, it hurts (/rs_lightningBlock 3, 0 = never;
  /rs_lightningForce 10, 0 = free).
- No Force power turns anyone's saber off.


BOTS AND NPCs
-------------
Bots and saber NPCs see the swing coming, estimate when it lands (full
swing or chained) and raise their guard with a deliberate error that
depends on skill:
- Apprentice holds too early, almost never gets a perfect and falls for
  feints.
- Knight mixes normal and perfect blocks and already uses the heavy guard.
- Master gets perfects often, counters with the quick attack and reads
  half of your feints.
- Grand Master almost always gets a perfect, rarely falls for a feint and
  never gives away a free poor block.
Bots fight like duelists: they keep their distance outside saber reach
(/rs_botSpacing), circle at walking speed, step in to strike and step out.
They commit when you open up: broken posture, special-move opening, a
swing that whiffed, a guard held too long or high posture. From Master up,
if you raise your guard in time for a perfect, the bot feints and waits;
in the middle of its own swing, it feints so it can defend. They step out
of the way of unblockable specials and do not throw the saber up close.
With high posture they back off along the walls, and fight when cornered.
Lightning: they raise the guard, or step aside. Now and then (less at high skill) a bot
raises its guard early on purpose: that is the time to catch its poor
block. Skill follows /addbot (1-2 Apprentice, 3 Knight, 4 Master, 5 Grand
Master); to force one, /rs_botSkill 1 to 4 (0 goes back to /addbot).
/rs_botDuel 0 gives bots back the JKA movement. NPCs keep their own Jedi
AI movement, with the Resolve defense.


THE HUD
-------
- Bottom left: the crystal in your saber style's color, Posture (the red
  mark is where the Force starts knocking you down), health, shield and
  Force.
- A ring around the crosshair while block is held: white is the perfect
  window, cyan a normal block, red a poor one.
- A label under the crosshair (PERFECT, BLOCK, POOR, CLASH, POSTURE
  BROKEN, DISARMED, DECISIVE BLOW), a yellow number over the opponent,
  a screen-edge flash and one Jedi Academy sound per result.
- A small bar over opponents' heads shows their posture.
- SCOREBOARD (TAB) in the same style: your place or the team scores, who
  defeated you, your row highlighted, bots and spectators.
Options (in the Resolve menu, F7, or the console):
  /rs_hudStyle 1|2       Posture in the corner, with health / bottom center
  /rs_hudVehicle 1|2|0   Vehicle on the HUD: 3D model / drawing / bars only
  /rs_hudTiming 1        training mode: exact timing of every block and
                         the last 10 (they fade /rs_hudTimingHold s later)
  /rs_hudColorblind 1    patterns instead of colors
  /rs_hudScale 1.5       everything bigger (0.5 smaller)
  /rs_hudChatScale 1.5   bigger chat text (0.5 smaller)
  /rs_hudRing 0, /rs_hudPosture 0, /rs_hudEnemy 0, /rs_hudText 0,
  /rs_hudFlash 0         turn each part off


MENUS
-----
- Language: top of the main menu (EN / PT) or Settings > Interface.
- Resolve menu: F7 (with the recommended keys) or /rs_menu. Rules, HUD,
  bots, keys.
- Rule presets (Resolve menu or console):
    exec resolve_padrao.cfg     perfect at 150 ms (default)
    exec resolve_treino.cfg     perfect at 250 ms, faster posture
                                recovery, Apprentice bots, training mode
    exec resolve_hardcore.cfg   perfect at 100 ms, slow posture recovery,
                                decisive blow +75%, Master bots
  Rules belong to the server (in your own game they change at once).
- Keyboard: arrows choose and change, Enter opens, Esc goes one step
  back, Q and E change tabs. Clicking the left arrow goes back an option.


CAMERA AND PHOTO MODE (1.0.4)
-----------------------------
Third-person camera: Esc > Camera opens a side panel with the game in view
to set distance, height, shoulder (side camera), angle, tilt, field of
view and smoothing, with Standard, Shoulder, Cinematic and Duel presets
(also in F7, Camera tab, and in the console: /rs_cam ombro). The server
caps distance and shoulder (rs_camMaxRange, rs_camMaxSide).

Photo mode: F8 (recommended keys) or /rs_photo. The interface goes away
and the camera is free:
  WASD move, Space and C up and down, Shift fast, Ctrl slow
  mouse look, wheel changes the lens, Q and E roll, R resets
  F orbits around a character, T switches the target
  1, 2, 3 recall a framing; Ctrl+1, 2, 3 save one
  left click takes the photo; right button (or Tab) hides the panel
  arrows work the panel: color filter, vignette, grain, letterbox,
  composition guide, lights, blade glow, hide yourself or the others,
  RESOLVE mark, JPG or PNG
  Esc (or F8) leaves
Time is yours (1.2.0): the scene starts paused, in demos and in your own
game against bots.
  P plays and pauses; Z and X change the speed (1/8 to 4 times)
  . (period) steps one frame, Shift + . steps ten; holding repeats
  , (comma) steps back one frame, Shift + , ten, demos only; holding
    repeats. "Go back 5 seconds" is in the panel, with Enter
    The last few minutes are instant. In a very long demo, before that, the
    demo restarts: open it from the Demos menu or with /rs_demo name
When you leave, the demo goes on from the instant it stopped. On someone
else's server nothing pauses: the game goes on and your character can be
hit; the camera stays close to you (rs_photoMaxRange) and the server can
turn the mode off (rs_photoOnline 0).
Photos go to Documents\My Games\OpenJK\resolve\screenshots.

Videos: stop on the frame where you want to start and press V.
  V starts recording (with 2 seconds to get ready) and, pressed again,
    finishes and saves. Esc also finishes and saves
  P pauses the recording: the scene stops with it. You can change the
    camera, step frames and take photos. P resumes the same video
- The camera is in your hands (mouse, WASD and wheel), with smooth movement
  ("Smooth the camera"). Or mark points with K (2 to 16): the video follows
  the path and ends by itself. L previews the path.
- "Scene in the video": moving, or still with only the camera moving.
- The video goes to ...\resolve\videos, a single AVI. Demos include sound
  (with s_UseOpenAL 0, the default); against bots there is no sound.
- If the demo ends while recording, the video is saved anyway.
- On someone else's server it does not record: record a demo (/record) and
  use Photo mode on it.
To turn it into an MP4 or GIF, use ffmpeg:
  ffmpeg -i video.avi -c:v libx264 -crf 18 -pix_fmt yuv420p video.mp4
  ffmpeg -i video.mp4 -vf "fps=20,scale=960:-1:flags=lanczos" video.gif
Photos larger than your screen: turn on DSR (NVIDIA) or VSR (AMD) and pick
the bigger resolution in game.


SABER LOOK, TRAIL AND COLOR (1.0.4)
-----------------------------------
The blade has a white core with a colored glow, and swings leave a bright
fan with a glowing edge, in the style of the SFX Sabers family. The trail
lasts a fixed time (18 ms), so it looks the same at any frame rate, and
only swings draw it: running or turning does not.
Character > Saber (main menu or in game):
- a kyber crystal for each color. The rainbow one is your own color, with
  Red, Green and Blue sliders (one set per saber with two sabers). The
  other players see it too; team games still force red and blue.
- Trail and its length: Resolve (wide, soft fan), Precise (short and sharp,
  the blade stretched along the swing, 10 ms), Classic (JKA) or none.
F7 > Effects also has the glow and core size.
Console: /rs_rgb1 00FFC8 (saber 1) and /rs_rgb2 (saber 2); "" goes back.


FIGHTING STYLES (1.1.0)
-----------------------
With ONE saber, pick your set in Character > Saber:
- Classic: Fast, Medium and Strong.
- Desann + 1 or Tavion + 1: plus one of those three, your choice.
- Saber & Blaster Pistol (1.2.2): only Desann or only Tavion, with a pistol.
  See below.
The style key (L) only goes through your set, and the Saber Offense level no
longer limits it. /rs_style desann (fast, medium, strong, tavion) jumps
straight to one; you can bind it: /bind h rs_style desann
With two sabers or a staff the key still turns off the second blade.
COMBOS: no style chains swings forever. Fast, Tavion, two sabers and the
staff stop at 5; Desann at 4; Medium and Strong are the original ones.
Server: /rs_allStyles 0 (JKA rule), /rs_comboFast, /rs_comboTavion,
/rs_comboDesann, /rs_comboDual and /rs_comboStaff (0 = no limit).


HOLSTER (1.1.0)
---------------
Out of your hand, the saber stays in sight: one on the belt, two on each side,
the staff across the back or behind the waist. On death it goes with the body.
Human characters only. Three ways to put it away:

- Take another weapon.
- By itself: 3 seconds after the blade goes off. Attacking or igniting brings
  it back at once (/rs_holsterAuto, in seconds; 0 = off).
- Hold the saber key (1) for 0.4 s: hands free. Attack punches; alternate
  attack kicks the way you are moving (forward when standing still). A tap on
  1 or blocking draws, blade already lit (/rs_holsterHold, in ms; 0 = off). For a
  key of its own: bind h rs_stow

A tap on 1 still turns the blade on and off. Mid-swing it is still the feint
and never puts the saber away. With the blade off, it ignites when you RELEASE
1. F7 > Effects has every option, with the staff's place (/rs_holster and
/rs_holsterStaff). Server: /rs_fists 0 turns the free hands off,
/rs_fistsKick 0 makes both attacks punch.


SABER & BLASTER PISTOL (1.2.2)
------------------------------
A fighting style for a single saber, in Character > Saber: Desann's or
Tavion's swings, your choice, and a DL-44 pistol on the left thigh. It is
the only style of the set: the style key does not change it.
- Hold ALTERNATE ATTACK to draw the pistol and aim; ATTACK shoots, 30%
  more often than the common pistol and with 30% faster shots. Let go and it returns to the holster.
- Not aiming, everything is the saber: same swings, block and posture.
- BLOCK drops the aim and raises the guard at once. Mid-swing, the pistol
  waits for the swing to end.
- The shot leaves the pistol and hits the point of the reticle, as with the
  firearms. Aiming slows you to a walk, and in the air the shot strays.
- Alternate attack is only the aim here: no thrown saber. In private
  duels the pistol stays in the holster, and the throw and the two-button
  special work. Desann + 1 and Tavion + 1 always have both.
F7 > Saber & Blaster Pistol: the pose (/rs_pistolPose 1 saber drawn back, 2
saber at the side) and the camera shoulder (/rs_pistolCam 0 left, 1 right).
Console: /rs_styleMain 6 and /rs_pistolStyle (4 Desann, 5 Tavion).
Not available in private duels, Siege and Jedi Master, and bots do not use it.
Server: /rs_pistolRule 0 turns it off for everyone; /rs_pistolRate 130 and
/rs_pistolSpeed 130 (% of the common pistol).


PRIVATE DUELS (1.3.0)
---------------------
The duel happens in its own DIMENSION: the same map, only for the two who
accepted. Nobody else's blows, shots, Force or sounds get in, and several
duels can run at once. Doors, lifts and chat stay shared.
- Challenge with your saber out (engage_duel, K in Jedi Academy). You need 5
  seconds without fighting to challenge or accept.
- Outside: you see the duelists and walk through them. /rs_duelView 1 makes
  them translucent, 2 hides them with their sounds (0 = visible).
- The winner returns with full health and Force, the shield from before and
  clean Posture. Canceled: both get back their health and shield.
- Bots accept, even in the middle of a fight with them (/rs_duelBots 0 = no).
- The screen shows the change of dimension and your score against that
  opponent (/rs_hudDuel 0 turns it off).
- The glow around you and your opponent: F7 > Duels, or /rs_duelGlow 0.
- Nothing hurts during the 2 s countdown, and both healths fill up.
AUTOMATIC MESSAGES in the chat, empty by default (F7 > Duels or console):
  /rs_msg enter Hi all          when you join the server
  /rs_msg duel Good luck, {name}
  /rs_msg win Good fight, {name}!
  /rs_msg lose Well played      /rs_msg lose clear  removes it
  /rs_msgDuelTo 1               only the opponent reads the duel ones
Server: /rs_duelHeal 0 (with the health each one had),
/rs_duelIsolate 0 (as in JKA), /rs_duelCalm 5000 (ms without
fighting), /rs_duelDistance 1024 (distance that cancels; 0 = never).


ARENA (1.3.1)
-------------
Another dimension of the same map, only with those who came in. The Main one
can't see, hear or hit it. FFA and Team FFA.
  /rs_dim                 goes there and back (also F7 > Arena, or a key)
  /rs_dim arena 3         brings the 3 nearest bots
  /rs_dim main 32         takes every bot back to the Main dimension
- Bots stay where they are until you bring them.
- It takes 5 s without fighting another player. Fighting a bot does not count.
- A duel started there ends there. NPCs stay in the Main dimension.
Server: /rs_arena 0 (off), /rs_arenaCalm 5000, /rs_arenaBots 1
(0 = nobody can bring them, 2 = they follow whoever is left alone).


PROFILE (1.3.1)
---------------
Character > Profile: kills, duels won / total, perfect blocks (of saber
blows), best streak, deaths, kills per death, decisive blows, returned shots
that hit, best duel streak and duels won without losing health. See all,
players or bots (NPCs included). Kills and duels also show in the main menu;
click your name there to open the Profile.
Saved on your computer, in rs_profile. Only you can see it. Reset numbers
clears it.


GRAPPLE (1.3.0)
---------------
Hold G (recommended keys; command +rs_grapple) to throw a hook where you aim
and be pulled there: wall, ledge or player.
- Let go to keep the momentum; jump to hop onto a ledge. Landing after it does
  not hurt. On a player, it lets go by itself a few steps away.
- It needs 3 s without fighting, lets go when you attack, block or get hit, and
  does not work in duels or while carrying a flag. Bots do not use it.
Server: /rs_grapple 0 (off), 1, 2 (also in duels), /rs_grappleRange 3000,
/rs_grappleSpeed 1100, /rs_grappleCalm 3000.


FIREARMS (1.2.0)
----------------
Hold BLOCK to aim.
- Aiming: attack shoots, alternate attack is the gun's special shot.
- Not aiming: attack punches, alternate attack kicks.
- Letting go of the aim during a charged shot does not waste it: it fires when
  you release the button. With the Disruptor, alternate attack while aiming
  opens the scope; letting go of the aim closes it.
- Aiming slows you to a walk, like the saber guard (/rs_gunWalk 0 lets you
  run while aiming). In the air it does not.
- Standing or walking, shots fly as in JKA. In the air or running they stray
  up to 3 degrees (/rs_gunRunSpread), and the reticle opens with them.
- Saber: a shot returned with the guard up for less than 150 ms goes back with
  50% more damage (/rs_gunPerfectMult). With Saber Defense 3, every one of
  them flies to your crosshair; with 1 and 2, only the first of each guard
  (/rs_gunPerfectAim 0 = never). Outside that window, as in JKA.
- Blocking shots costs Posture: 20% of their damage (/rs_shotPosture), more
  once the guard is in the red, half in the heavy guard. One second of fire
  never costs more than one saber blow.
- Bots and saber NPCs block shots too (/rs_botShots). An Apprentice lets the
  Posture break; the others stop before that and dodge until it recovers.
- 8 seconds without aiming or shooting and the gun goes to the holster: pistol
  on the leg, others on the back (/rs_gunHolster; 0 = never). Visual only.
- Grenades, mines, emplaced guns and vehicles: as in JKA. The DL-44 pistol
  uses no ammo, as in the original multiplayer.
- The crosshair sits on the exact point the shot hits, with the shoulder
  camera too.
Options in F7 > Firearms: zoom, reticle, shoulder camera, holster and the
weapon strip. Server: /rs_gunAim 0 goes back to the JKA way.


CROSSHAIR (1.1.1)
-----------------
F7 > Crosshair: the game's crosshairs, 16 new ones and any you install, with
size, opacity and your own color. Your own images: PNG or TGA, transparent,
with sides of 32, 64, 128 or 256, in GameData/resolve/gfx/crosshairs.
Crosshair mods (.pk3) go in base or resolve and show up by themselves; two
mods that replace the same image cannot both appear.
Servers with sv_pure 1 only accept files they also have: there, your own
images may be replaced by the game's crosshair.
Perfect block flash (/rs_hudFlash): 1 screen edge, 2 crosshair, 0 off.


CUSTOM CHARACTERS (1.1.1)
-------------------------
Every character in base or resolve appears in Character > Model, even with no
icon or in packages the original game did not list.


DEATH: RAGDOLL AND DISMEMBERMENT (1.0.4)
----------------------------------------
On by default; options in F7 > Effects.
- Ragdoll: right after death the body goes limp and is thrown in the
  direction of the blow, harder on a decisive blow. Only human skeletons
  (other species keep the death animation). It is only visual: nobody
  collides with a body, and a living player never ragdolls.
- Dismemberment: a saber kill can cut hands, arms, legs, head or torso.
  No blood: the cut glows and cools down. Full, Limbs only or Off.
  In your own game the menu also sets the server rule (rs_dismember); on
  other servers it only changes what you see. Models without cut caps are
  not cut. /rs_dismemberChance sets how often (100 = always).
- The server also gives the body a small push (rs_deathPush 160, 0 = off).


SERVER (1.3.4)
--------------
Esc > Server, or F7 > Server. Everything works by command too.
FOR PLAYERS
  /rs_report player reason     calls the staff
  /rs_ignore player            their chat and challenges are gone just for you
                               (again = back)
  The combat rules belong to the owner: /rs_info shows only your own options,
  unless the staff opens the server's.
  With another version of Resolve, people only watch; without it, they cannot
  stay (the owner's choice).
FOR THE STAFF
  /rs_code code account password   creates your account with the code you got
  /rs_login account password       signs in (the game remembers); /rs_logout
  /rs_passwd new_password          changes the password
  /rs_admin                        every command your level can use
  Examples: /rs_admin mute someone 10m reason   /rs_admin noduel someone 7d
            /rs_admin ban someone 30d           /rs_admin map mp/ffa5
            /rs_admin god (invincible)          /rs_admin vanish (invisible)
  moderator  warns, mutes, freezes, kicks, forbids duels, moves people
  admin      also bans, brings, changes map and mode, bots, votes, and turns
             invincible or invisible (only the staff sees them)
  owner      also edits the rules (F7) and looks after the accounts
IN YOUR OWN GAME you already are the owner, no account needed.
24-HOUR SERVER: the "server" folder of the zip installs one on a VPS or on your
PC. Guide: server/README_SERVER.txt.


DEMOS
-----
In a match, in the console:
  /g_synchronousClients 1   (only in a game you host; smoother recording)
  /record name              start recording
  /stoprecord               stop
Watch them from the Demos menu or with /demo name. Files go to
Documents\My Games\OpenJK\resolve\demos.


COMMANDS AND TWEAKS
-------------------
/rs_info            version and current values (/rs_info tudo explains
                    each; /rs_info rs_pbWindow explains just that one)
/rs_debug 1 or 2    the console prints every result (2: bots too)
+rs_block           hold to block (bind it to a key)
+rs_grapple         hold for the grapple (G with the recommended keys)
/rs_photo           Photo mode (F8 with the recommended keys)
/rs_demo name       plays the demo; Photo mode can go back in time in it
/rs_cam name        camera: padrao, ombro, cinematica or duelo
Every rule number is a server rs_* cvar. Examples:
  /rs_pbWindow 200          bigger perfect window
  /rs_postureDecay 10       posture drains twice as fast
  /rs_breakTime 2000        broken posture lasts longer
  /rs_breakMode 1           broken posture also disarms (2 = knockdown)
  /rs_quickAttack 0         no quick attack
  /rs_autoParry 0           the saber does not follow the swing on its own
  /rs_forceKnockPosture 0   Push knocks down like in JKA again
  /rs_specialsBlockable 1   special moves become blockable
  /rs_idleStance 0          back to JKA's standing fighting stance
  /rs_enable 0              turns the mod off (original JKA combat)


KNOWN LIMITS
------------
- The console and the engine's error messages are the game's originals.
- The window's name and icon come from OpenJK or EternalJK.


UNINSTALL
---------
Delete the "resolve" folder and Resolve.exe. The game and OpenJK are not
changed.


LICENSES AND CREDITS
--------------------
- Code: https://github.com/brunomaciel-arch/Resolve
  (and the "fonte" folder in this package, a patch over OpenJK). GPLv2,
  the same license as OpenJK and Raven's released Jedi Academy code.
- Bugs and ideas: https://github.com/brunomaciel-arch/Resolve/issues
- Interface fonts: Rajdhani (Indian Type Foundry), Inter (The Inter
  Project Authors) and JetBrains Mono (JetBrains), under the SIL Open Font
  License 1.1 (fonts/licencas inside zz_resolve.pk3).
- The menus use the names and commands of the game's original menus,
  released by Raven (GPLv2); the drawing is Resolve's.
- The holster started from the idea in Jedi of Freedom's EternalJK (lumaya
  and JoFKypdurron, GPLv2), and so did the isolated duels and the grapple.
- Star Wars and Jedi Academy are trademarks of their owners. Resolve is a
  non-commercial fan mod.
