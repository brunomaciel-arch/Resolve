# Changelog

All notable changes to Resolve. The detailed history, in Portuguese and covering every development
build, is in [resolve-assets/docs/CHANGELOG.md](resolve-assets/docs/CHANGELOG.md).

1.0.3 is the first public release; 1.0.0 to 1.0.2 were test builds.

## [1.3.5] - 2026-12-29

A fix for Linux. Combat, menus and rules are the same as in 1.3.4, and the two versions play together.

### Fixed
- Linux: the game and the dedicated server did not open on Ubuntu 22.04, Debian 12 and other systems of that age, because the
  modules needed a newer C++ library (`GLIBCXX_3.4.32`).

## [1.3.4] - 2026-12-28

Server administration: accounts for the staff, tools inside the game, and a kit that puts a dedicated server online.

### Added
- **Staff accounts** with three levels: moderator, admin and owner. The first owner uses a code that the server shows once; another one
  comes from `rs_admin code owner` in the server window. Everyone else is invited from the menu or with `/rs_admin invite` and `/rs_admin code`. The game remembers the login for each server.
  Owners can change the level of any account or remove it.
- **Server menu** (**Esc › Server** or **F7 › Server**): players, penalties, reports, match, accounts and settings. Everything
  in it can also be done with commands: type `/rs_admin` for the list.
- **Moderators** warn, mute, freeze, kick, forbid duels (`/rs_admin noduel`), end a duel, and move to spectator, to the Arena or to a team.
  **Admins** also ban, go to a player or bring one, become invincible (`god`) or invisible to everyone but the staff (`vanish`), change map and mode, add bots and control votes. **Owners** also edit the combat rules.
- Penalties take a time (`10m`, `2h`, `7d`, `0` for no end) and a reason, last through map changes and restarts, and are tied to the
  game's identifier and, for some hours, to the IP address. Everything the staff does goes to `rs_admin.log`.
- **For players**: `/rs_report` calls the staff, and `/rs_ignore` hides the chat and the challenges of someone just for you.
- **Chat antispam**, a **welcome message**, **idle players to spectator**, and a choice for whoever joins without Resolve or with another
  version. By default another version only watches, and whoever does not have Resolve cannot stay (`rs_needMod`).
- **Map rotation** by number of players, with an optional mode for each map (`rs_rotation.txt`). In the server kit, the next map starts by itself a few
  seconds after the final scoreboard, with no clicks needed (`d_noIntermissionWait`).
- **Dedicated server kit**, in the `server` folder of the zip: installer for a Linux VPS, scripts for Linux and Windows that reopen the
  server after a crash and renew it once a day while empty, daily backup of accounts and settings, and one command to update.

### Changed
- **Connection and loading screens** show 19 pictures taken in the game with Photo mode, a different one each time. The drawn artwork is gone.
- **Combat rules belong to the owner.** On other people's servers, `/rs_info` shows only your own options, and F7 shows the rules
  as hidden, unless the staff makes them public (`rs_infoPublic`). Only owners edit them, from F7 or with `/rs_admin set`.
- In your own game nothing changes: you are the owner, with no account needed.

### Fixed
- **"POSTURE BROKEN" and "DISARMED" over other players** no longer show through walls or from far away: they follow the same rule as the Posture bar.
- **Linux**: the modules no longer need the newest glibc. Debian 12 and Ubuntu 22.04 also needed the fix in 1.3.5.

## [1.3.3] - 2026-12-28

The whole HUD and interface redrawn, and blades that really meet. What remains of the original is what the engine itself draws, such as the console.

### Added
- **Vehicle HUD** for speeders, ships, walkers and mounts: the game's own 3D model, live, with the damage on each side; speed,
  turbo, hull, shield, weapons, round radar, target lock, lead point and missile warning (**F7 › HUD › Vehicles**,
  `rs_hudVehicle`, `rs_hudLead`).
- **Duel challenge window**, with the key that accepts it and the time left.
- Server browser: a mark on the servers that run Resolve, and their rules in the server card.
- Siege menus (team and class, objectives, voice commands) in the new design.
- **`resolve.cfg`**: keys, video, sound and mod options in one file inside the `resolve` folder, the same for OpenJK and
  EternalJK, for whoever starts with `Resolve.exe` on Windows. The latest change wins, passwords are left out, and the settings
  each engine had before are kept in `openjk_antes.cfg` or `eternaljk_antes.cfg`.
- **Blades meet on a block**: the two sabers really touch, the swing stops for an instant, the sparks come from where they
  cross, and the whole body gives way. New sounds, made for the mod: one for each result, in three variations. Only what you see
  and hear changes: timing, damage and Posture are the same (**F7 › Guard and Posture**, `rs_contact`, `rs_contactStop`,
  `rs_contactBody`).

### Changed
- **HUD**: larger and clearer health, armor, Force and Posture, each with its number; the guard ring shows the perfect, normal
  and poor windows; the last 10 guards show the perfect ones in a row and your average; the kick wait has its own mark.
- **Menus**, scoreboard, loading and connection screens, chat, weapon, item and Force selection, scopes: all in the same design,
  drawn for 1920x1080 and scaled to any screen from 640x480 to 4K, 4:3 to 32:9. Letters are never stretched or enlarged.
- **F7** has four groups (Combat, Screen, Match, System) and shows what each HUD option changes. In a match, the game stays in
  view behind the menus. Esc goes one step back. Q and E change tabs.
- **Posture recovery**: 5 points per second, instead of 3 (`rs_postureDecay`). After a broken guard it is still 15.
- **Poor block**: 25% of the damage gets through, instead of half, and 12.5% on a heavy guard, instead of 25% (`rs_blockPoorDamage`, `rs_heavyPoorDamage`).
- `rs_hudStyle` 0 (the original HUD) and `rs_hudSelect` are gone.

### Fixed
- **Private duels start with full health** for both: it fills up during the countdown. Someone hit just as the duel was accepted
  used to start it nearly dead. A challenged bot also stops attacking while it answers (`rs_duelHeal`).
- **Mind trick and cloaking**: whoever is hidden from you by them no longer has the Posture bar, name, warnings, rocket lock or grapple rope
  drawn over them. With Force Sense on, all of it shows, like the player.
- **Saber menu**: the sabers no longer sit behind your own color (RGB) sliders, and the list opens on the hilt in use.
- In the main menu, before the first match, some options showed the wrong value (crosshair size, radar, field of view).

## [1.3.2] - 2026-12-27

Combat with a higher skill ceiling. Every rule has its own cvar and a place in the new **Combat** tab of the F7 menu.

### Added
- **Kick on its own key** (`+rs_kick`), in every saber style, with free hands and with a gun. No key by default: pick one in
  Settings › Keys › RESOLVE (suggestion: X). Someone who just took your perfect block gets +15 Posture and falls; on a
  special-move opening or at 80 Posture or more, +5 and a fall; anyone else, +5 and a light nudge. If it fills the bar, the
  guard breaks as usual. 5 s between kicks, even when they miss (`rs_kickWait`). Landing one uses up the counter bonus.
- **Rolling away from a kick** after 0.4 s, in any direction, diagonals included (`rs_kickRoll`). Other falls keep 0.7 s.
- **The staff can be thrown** with the alternate attack. Both blades stay lit, but only one deals damage in flight
  (`rs_throwOneBlade`).
- **Saber Defense 3 blocks Force Lightning**: facing it, with the guard up or in a swingblock, no damage at all. It spends 10
  Force points per second, and hurts when they run out (`rs_lightningBlock`, `rs_lightningForce`).
- **Combat** tab in the F7 menu.

### Fixed
- **Camera spinning** in the Shoulder and Cinematic presets, at high FPS. The shoulder offset was added again every frame.
- **Bots stuck against walls** when backing off with high Posture. They now go along the wall, or fight when cornered.
- **Lower FPS with many bots.** Bodies that have settled are no longer calculated, collision tests skip whoever is out of the
  way, and only the 8 nearest sabers light the scene (`rs_saberLights`, **F7 › Effects**). In a test with 20 bots: 11% more FPS.

### Changed
- **Pressing block again within 0.4 s** after a guard that blocked nothing no longer renews it: its time goes on, with no
  perfect (`rs_guardResume`). A guard that blocked a saber blow, perfect or normal, can be pressed again at once, with a
  fresh time and the right to a perfect (`rs_guardFree`).
- **Heavy guard** only while walking with the walk key (`rs_heavyStill`). Standing still keeps the faster Posture recovery.
- **Feint**: only up to 85% of the swing, by style (`rs_feintLimit`, replaces `rs_feintWindow`), and it costs 4, 8, 12,
  16... Posture in a row (`rs_feintPosture`, `rs_feintReset`). The first swing within 1 s after it, if blocked, adds 5
  Posture (`rs_feintBonus`).
- **Swings in a row in the same direction** press less: 15, 12, 9, 6 (`rs_repeatDrop`, `rs_repeatMin`, `rs_repeatReset`).
- **Posture recovery**: starts after 3 s instead of 2, still at 3 points per second. Saved old defaults are updated
  once; any other value stays. The Hardcore preset is now 3.5 s and 1 point.
- **A broken guard no longer empties the bar**: you come out with it full (`rs_breakPosture`). 1 s later it starts to fall, 15
  points per second until empty, even while running or wounded (`rs_breakDelay`, `rs_breakDecay`,
  `rs_breakDecayFull`). Swinging halves it (`rs_breakDecaySwing`). Being attacked again, or having your own swing
  blocked (`rs_breakBlocked`), freezes it where it was for 3 s. A perfect block, on a blow or a shot, never breaks whoever makes it (`rs_pbSafe`). The Training preset still empties it.
- **A broken guard** leaves you open for 1.5 s instead of 3 (`rs_breakTime`).
- **Only what you changed is saved.** `openjk.cfg` used to keep every rule and option, so new defaults never reached whoever
  had played before. Now a value equal to its default is not written, and your own choices stay. The console lists the
  rules that are not at their default when a map loads.
- Joining someone else's server no longer leaves their rules in your configuration.
- The menu shows which package the files came from, next to the version, and warns if they are from different ones.
- The strike against someone on the ground (forward + attack) costs no Posture and leaves no opening (`rs_stabFree`), and
  comes out right after a kick when the keys are already held.
- Bots vary their swings, bait with feints, press again after a block and, from Knight up, choose between striking and
  kicking. They now estimate swings from the real animation times.

## [1.3.1] - 2026-12-26

### Added
- **Shots to the crosshair** (`rs_gunPerfectAim`): a shot blocked in the perfect window flies to where you are aiming, still
  with 50% more damage. With Saber Defense 3, all of them. With 1 and 2, only the first of each guard. Outside the window,
  nothing changes. Bots and NPCs do it with an error that depends on their level.
- **Weight of the guard** (`rs_shake`): the view shakes with each block, more as your Posture fills up and above all after
  80. A perfect block and a broken guard shake it the most. Your aim does not move.
- **Critical Posture**, from 80 on: an unstable saber hum, a low beat that speeds up (`rs_critSound`) and a flickering
  Posture bar (`rs_critBar`).
- **Perfect block cues**: a ring that closes for as long as your counter deals extra damage (`rs_perfectRing`), the blade
  that goes white for an instant (`rs_perfectBlade`) and a tone that rises with each one in a row (`rs_perfectTone`).
- **Arena** (`/rs_dim`): a second dimension of the same map, only with those who came in, in FFA and Team FFA. Bots stay
  where they are until someone brings them: `/rs_dim arena 3` brings the three nearest, `/rs_dim main 32` takes them back. It takes 5 seconds without fighting
  another player. Server: `rs_arena`, `rs_arenaCalm`, `rs_arenaBots`.
- **Profile tab** in Character: kills, duels won out of the total, perfect blocks, streaks, deaths, decisive blows, returned
  shots that hit and duels won without losing health, against players, bots or both. Kills and duels won also show in the
  main menu. Saved only on your computer. Perfect blocks count saber blows, not shots.
- **Guard and Posture** and **Arena** tabs in the F7 menu.
- **Borderless full screen**, in Settings › Display, next to full screen and window. The resolution list now has the current
  sizes (1366x768, 1600x900, 1920x1080, ultrawide and 4K).
- **Screenshot key** in Settings › Keys › RESOLVE.

### Changed
- **Saber & Blaster Pistol**: the pistol fires 30% more often than the common one and its shots fly 30% faster, up from 20%
  (`rs_pistolRate`, `rs_pistolSpeed`). A saved 120 becomes 130 once; any other value stays.
- **Breaking a guard shoves the player to the side of the blow** (`rs_breakPush`): a swing from their left sends them to the
  right, and an overhead one sends them back. It never throws anyone off a ledge.
- **0.6 s after the break, they can walk again**, at 70% speed, and try to escape the decisive blow (`rs_breakMove`,
  `rs_breakMoveSpeed`). Still no blocking, attacking, jumping or Force. Bots from Knight up run too.
- Large menus no longer take up to two seconds to show their last items.

### Fixed
- **Blurry, stretched text** in the menus, HUD, scoreboard and chat. OpenJK picked letters made for 480 lines on every screen
  below 960 lines (1600x900, 1366x768, 1280x720), and EternalJK did it at any resolution. Resolve now picks the size itself.
  Letters are also a little sharper at 1920x1080.
- Narrow, spaced-out letters the first time Resolve opened on the Jedi of Freedom build of EternalJK.
- **A key bound to `screenshot` did nothing with a menu open.**
- The 1280 x 720 option in Settings › Display opened the game in 800x600.
- With the keyboard, Enter did not change an option unless the mouse was over it.
- **Saber & Blaster Pistol**: holding attack and then alternate attack started Desann's or Tavion's special and the pistol never
  came up. In this style alternate attack now only aims: the swing in progress ends and the pistol is drawn. The
  two-button special only works in private duels, where the pistol stays in the holster (Desann + 1 and Tavion + 1 always
  have it).
- **Grapple**: letting go could leave the character in a crouched pose in the air. They now fly with open arms until they land.

## [1.3.0] - 2026-12-25

### Added
- **Isolated private duels**: each pair fights in its own dimension of the same map, and several duels can run at once.
  Bodies, blades, shots, Force, effects and sounds do not cross. Doors, lifts and chat stay shared
  (`rs_duelIsolate`, on by default).
- Outside a duel, you see the duelists and walk through them. `rs_duelView` makes them translucent or hides them.
- **5 seconds without fighting** before challenging or accepting (`rs_duelCalm`), with a notice of how long is left.
- Bots accept private duels, even in the middle of a fight with them (`rs_duelBots`).
- Notices for the change of dimension, with what each one is for, and a score against each opponent (`rs_hudDuel`).
- **Automatic chat messages** when joining the server and when starting, winning or losing a duel: `/rs_msg`,
  `rs_msgEnter`, `rs_msgDuelStart`, `rs_msgDuelWin`, `rs_msgDuelLose`, `rs_msgDuelTo`.
- **Duels tab** in the F7 menu.
- The glow around you and your opponent during a duel is optional (`rs_duelGlow`, F7 > Duels).
- **Grapple** (`+rs_grapple`, hold; G in the recommended keys): pulls you to the wall, ledge or player you aim at, up to
  3000 units away. It takes 3 seconds without fighting (`rs_grappleCalm`), lets go when you attack, block or get hit, and
  does not work in duels. Server: `rs_grapple`, `rs_grappleRange`, `rs_grappleSpeed`. The idea comes from EternalJK.

### Changed
- The winner of a private duel also gets back full Force, the shield from before the duel and clean Posture. A canceled
  duel gives both players the health and shield from before it.
- Duel results show in the middle of the screen only for the two duelists; everyone else gets a console line.
- **Whoever is perfectly blocked cannot raise the guard while the saber arm is thrown back** (`rs_pbOpen`), so the counter
  lands. After the first hit they recover in 0.3 s.
- **The opening after a perfect block now lasts the same for every saber type** (`rs_pbOpenTime`, 1.2 s). It used to follow
  the animation: from 0.6 to 1.5 s with one saber, depending on the swing, and always 0.85 s with two sabers, which could
  guard and attack again sooner. The arm stays thrown back and only
  comes down near the end, so you can see when the other player is ready again.
- **Blocking shots costs Posture** (`rs_shotPosture`): 20% of the shot's damage in a normal block (E-11: 4, against 15 for a
  saber blow), almost three times that once the guard is in the red, half in heavy guard and 1 in the perfect window. All
  the shots of one second never cost more than one blow, so rapid fire wears a guard down without breaking it at once.
- **Bots and saber NPCs block shots** (`rs_botShots`), each at their own level. An Apprentice holds the guard until it
  breaks. From Knight up they stop before their Posture breaks and step out of the line of fire until it recovers. Master
  and Grand Master renew the guard before it turns red and try perfect blocks on spaced shots. A saber swing always comes
  first, and next to the shooter they attack instead.
- **Saber & Blaster Pistol**: the pistol fires 20% more often and its shots fly 20% faster (`rs_pistolRate`,
  `rs_pistolSpeed`). The common pistol is the same.
- The distance that cancels a duel is now a server rule (`rs_duelDistance`, 1024 as in Jedi Academy).

### Fixed
- **Blocks that cost no Posture.** A swing that touched you later than the previous one was taken for the same swing, and
  the lightest contacts were not counted at all. Every swing you defend now counts exactly once. In a controlled test with
  held combos, the old build charged 6 of 75 swings and the new one every swing that reached the guard.
- A blade passing close to a raised guard without touching the body, or swallowed by the other saber's collision box, now
  counts as a block. A blade on its way back from a swing no longer shows a parry that never happened.
- The guard now really follows the incoming swing before it lands, and only when the swing can reach you.
- Counter and decisive blow bonuses, and the damage that passes a weak block, now apply to the whole swing instead of only
  its first contact.
- Raising the guard halfway through a swing that already hit you is a normal block, not a perfect one.
- Thrown sabers follow the same timing rules and cost Posture when blocked.
- Holding attack behind the guard (quick attack) no longer lets shots through.
- A perfect block costs 3 Posture in heavy guard too (it was rounded down to 1).
- A swing started before accepting a duel could hit during the countdown. Both players now drop what they were doing,
  and nothing hurts until it ends.
- A duelist who became a spectator could leave the other one stuck in the duel.

## [1.2.2] - 2026-12-24

### Added
- **Saber & Blaster Pistol**: a fighting style for a single saber, with Desann's or Tavion's swings and a DL-44 in the
  left hand. Hold alternate attack to draw it and aim, attack shoots, block drops the aim and raises the guard at once.
  The barrel follows the real line of the shot. Pick it in Character > Saber (`rs_styleMain 6`, `rs_pistolStyle`).
- Two aiming poses (`rs_pistolPose`) and either shoulder for the camera (`rs_pistolCam`), in the new
  **Saber & Blaster Pistol tab** of the F7 menu. Server: `rs_pistolRule`.

### Fixed
- On long frames or with `pmove_fixed`, the mod's rules read buttons they had already removed earlier in the same frame.

## [1.2.1] - 2026-12-24

### Fixed
- **Picking an image in the menus**: in the crosshair, character and custom character lists, the highlighted
  (and chosen) image could be a different one from the one under the mouse, from the second row on. Drawing,
  mouse, keyboard and scrolling now share the same layout.
- Clicking the empty space of those lists no longer picks anything, and the right corners are clickable again.

### Changed
- Those lists scroll by whole rows, answer to the four arrow keys, and show the scroll bar only when there is
  something to scroll (at the bottom for heads, torsos and legs).

## [1.2.0] - 2026-12-23

### Added
- **Aiming with firearms** (`rs_gunAim`): hold block to aim; attack shoots and alternate attack is the special shot.
  Without aiming, attack punches and alternate attack kicks. Charged shots are not lost when the aim is released, and
  the Disruptor scope closes with it. Bots follow the same rule.
- **Aiming slows you to a walk** (`rs_gunWalk`), like the saber guard. In the air it does not.
- **Zoom and reticles**: light zoom (`rs_gunZoom`), over-the-shoulder camera (`rs_aimCam`) and a reticle for each gun
  (`rs_aimReticle`) that opens with the real spread and shows the charge.
- **Spread in the air or while still running** (`rs_gunRunSpread`, 3 degrees). Standing or walking is steady.
- **Stronger perfectly returned shots** (`rs_gunPerfectMult`, 150%; `rs_gunPerfectMax` caps repeated returns).
- **Automatic gun holster** (`rs_gunHolster`, 8 s): pistol on the leg, other guns on the back, crossed over the staff.
- **Weapon HUD**: weapon name, segmented ammo with a low-ammo warning, and a Resolve-style strip for weapons, Force
  powers and items (`rs_hudSelect`).
- **Firearms tab** in the F7 menu.
- **Photo mode controls time**: a real pause in demos and against bots (leaving continues from the same
  instant), `P` play/pause, `.` and `,` step a frame forward and back (back in demos only), `Z`/`X` speed from 1/8x to 4x.
- **Video recording you can pause**: `V` starts from the frame on screen, `P` pauses and resumes, `V` or Esc
  saves one AVI. Free camera with smoothing (`rs_photoSmooth`) or a path; against bots it now makes an AVI too.
- `/rs_demo name` plays a demo that Photo mode can rewind (the Demos menu does the same).

### Changed
- Holding the guard or the aim no longer starts the idle animation.

### Fixed
- The Demos menu was empty: it never loaded the list.
- Photo mode: recording stopped as soon as it started, because the typed character counted as a key press.
- Photo mode: demos did not really pause. They jumped ahead on leaving, and kept playing in EternalJK.

## [1.1.1] - 2026-12-23

### Added
- **Kicks with free hands** (`rs_fistsKick`): with the saber put away, attack punches and alternate attack
  kicks forward, back, left or right, the way you are moving (forward when standing still), and also in
  the air. Same damage and push as the staff kick; the guard and swingblock stop it, and it only knocks
  down exposed players.
- **Crosshair tab** in the F7 menu: a grid with the game's crosshairs, 16 new ones and any you install, plus
  size, opacity, your own RGB color (always, or tinted by target), and hiding it during saber swings. Crosshair
  mods in `.pk3` show up by themselves; loose PNG or TGA files go in `resolve/gfx/crosshairs`.
- **Perfect block flash** (`rs_hudFlash`): around the screen edge, a ring opening from the crosshair, or off.
- Characters with no icon appear in the character list with a silhouette and their name, and so do skin variants
  that have an icon.

### Changed
- The crosshair is no longer stretched on widescreen.

### Fixed
- **Custom characters missing from the character list**: packages (`.pk3`) made without folder entries were
  never listed, and long lists were cut short.
- Opening the character menu could switch your character after installing or removing another one.
- The character list marked the first character when yours was not in it.

## [1.1.0] - 2026-12-23

### Added
- **OpenJK and EternalJK**: the same mod runs on both, and their players can share a server.
  `Resolve.exe` opens either engine and asks once when both are in the folder (hold Shift to be asked
  again; `-openjk` or `-eternaljk` to choose directly).
- **Desann and Tavion styles for everyone** (`rs_allStyles`): with one saber, pick a set in Character ›
  Saber: classic (Fast, Medium, Strong), Desann + 1 or Tavion + 1. The style key goes through that set,
  and `/rs_style <name>` jumps to one of its styles. Master and Grand Master bots use them too.
- **Combo limits** (`rs_combo*`): Fast, Tavion, two sabers and the staff stop at 5 swings, Desann at 4.
  Medium and Strong already had a limit and are unchanged. 0 brings back the original behavior.
- **Visible holster** (`rs_holster`): the hilt hangs on the belt, one on each side with two sabers, or
  across the back or behind the waist with the staff (`rs_holsterStaff`). It follows the body in the
  ragdoll. Human characters only.
- **Three ways to put the saber away**: take another weapon; wait 3 seconds with the blade off
  (`rs_holsterAuto`); or hold the saber key for 0.4 s (`rs_holsterHold`, or `/rs_stow` on a key of its
  own) to free your hands: attack punches, and a tap on the key or blocking draws. Servers can turn the
  free hands off (`rs_fists 0`).

### Changed
- With the blade off, the saber key ignites it when released, to tell a tap from a hold. Turning the
  blade off and the feint work as before, and a press during a swing never puts the saber away.

### Fixed
- Crash when opening the menu on Jedi of Freedom's EternalJK.
- Holding the saber key no longer switches the blade on and off repeatedly.
- Changing weapons with the blade already off no longer plays the switch-off sound again.

## [1.0.4] - 2026-12-22

### Added
- **Photo mode** (`/rs_photo`, F8 with the recommended keys): free camera with collision, orbit around
  any character, lens in mm and roll, eight color filters, vignette, film grain, letterbox
  (2.39:1 to vertical 9:16), composition guides, up to three studio lights, blade glow, hide yourself
  or the other characters, an optional RESOLVE mark, three saved framings, and JPG or PNG photos with
  no interface.
- **Short videos from a camera path**: mark 2 to 16 points (K), preview (L) and record (V), with no
  interface and at a fixed frame rate: an AVI from the engine's own recorder in demos, or a JPG per
  frame over a frozen scene against bots (the engine only records AVI from demos).
- The scene **really freezes in demos** (`cl_freezeDemo`, "." steps a little) **and in your own game
  against bots** (the engine pauses a local server with a single human). On other people's servers
  Photo mode only adjusts the camera and the image: the game goes on, the camera stays close to you
  (`rs_photoMaxRange`) and the server can turn it off (`rs_photoOnline 0`).
- **Camera settings with the game in view**: Esc › Camera opens a side panel (also a Camera tab in the
  Resolve menu) with distance, height, shoulder, angle, tilt, field of view and smoothing, a reset per
  row and four presets (`/rs_cam padrao|ombro|cinematica|duelo`). The shoulder offset is no longer a
  cheat cvar; the server caps distance and shoulder (`rs_camMaxRange`, `rs_camMaxSide`), and the
  shoulder offset no longer goes through walls.
- **New saber blade and trail**, in the style of the SFX Sabers family (new code and textures): white
  core, colored glow, and a bright fan with a glowing edge on swings. The trail lasts a fixed time
  (`rs_trailTime`, 18 ms), so its length does not change with the frame rate; the arc is curved even at
  low FPS; running or turning the camera does not draw it. `rs_trail 3` is the **Precise**
  trail: short (`rs_trailTimeSharp`, 10 ms) and sharp on every edge, the blade itself stretched along the
  swing. `rs_trail 1` brings back the JKA blade and trail, `0` removes the trail. Size options: `rs_bladeGlow`, `rs_bladeCore`.
- **Your own blade color (RGB)** for each saber, seen by the other players (`rs_rgb1`, `rs_rgb2`).
  Players and servers without Resolve see the closest standard color. Team games still use red and blue.
- **Kyber crystals** replace the color swatches in the saber menu, with the trail options and RGB
  sliders on the same screen.
- **Ragdoll on death** (`rs_ragdoll`), thrown by the blade that killed, harder on a decisive blow. Human
  skeletons only; same fall speed at any frame rate; up to eight bodies fall at once.
- **Full dismemberment** (`rs_dismember`, `rs_dismemberChance`, client view `rs_dismemberView`): limbs
  fly with the blade, spin, and the cut glows and cools down. No blood. Decisive blows always cut.
- **Effects** tab in the Resolve menu (F7).

### Changed
- "Use recommended keys" also binds Photo mode to F8.
- Saber kills push the body in the direction of the blow (`rs_deathPush`, 160; 0 = as in JKA).
- In the main menu, before the first match, the Resolve options now show their real default values.
- `g_dismember` and `cg_dismember` are no longer used: `rs_dismember` and `rs_dismemberView` replace them.

## [1.0.3] - 2026-12-20

### Added
- **Swingblock** (as in Movie Battles II, `rs_swingBlock`): holding block during your own swing raises
  the guard the moment the swing ends. While swingblocking, kicks and punches from the front do not
  get through, and the swing does not chain into the next one. It does not work while jumping or
  airborne, or while staggered by a perfect block.
- **The guard stops kicks and punches** from the front, with no damage or push, for
  `rs_meleeBlockPosture` (5) posture, half in heavy guard.
- **Running with the guard up slows you to a walk** (`rs_guardWalk`); only the walk key or standing
  still gives the heavy guard.
- **Grand Master** bot skill (`/addbot <name> 5` or `rs_botSkill 4`).
- **Bots fight like duelists** (`rs_botDuel`, `rs_botSpacing`, `rs_botFeint`): they keep their
  distance, commit on openings, read early guards with feints, see through feints at high skill and
  swingblock their last swing.
- HUD texts follow the menu language (English or Portuguese).
- `rs_hudChatScale` (also in the Resolve menu, HUD tab) sets the chat text size.
- Repository: README with screenshots, generated cvar reference, build guide, one-command build
  script and GitHub Actions build.

### Fixed
- Bots holding block during their own swing never raised the guard; they now feint or swingblock.
- Bots raised their guard late against chained swings and quick attacks; chained swings now have
  their own timing estimate, and bots also learn from the hits they take.
- The chat became tiny with the Resolve fonts; it now has a readable default size.
- Bots "walking" for the heavy guard sent full movement, so the walk key was dropped by the movement
  code.

## 1.0.2 - 2026-12-20

### Fixed
- Light and Dark side Force powers overlapping in the Force screen.
- FPS counter, duel names, chat and centered messages still used the game's old fonts; the console
  character grid was redrawn in JetBrains Mono.

## 1.0.1 - 2026-12-18

### Added
- Scoreboard (TAB) in the Resolve design: placement or team scores, who defeated you, bots, ready
  players, flags and spectators.

## 1.0.0 - 2026-12-18

First complete version.

### Added
- Timed blocking with perfect, normal and poor results; anti-spam; saber that follows the incoming
  swing; 240° block arc.
- Posture in place of stamina, broken posture with a decisive blow, heavy guard, counter, disarm,
  quick attack, feint, interrupt and clash.
- Unblockable special moves that leave their user open; kicks that only knock down exposed players;
  Force powers that never switch sabers off.
- Bots and saber NPCs that block with timing at three skill levels.
- New HUD, menus, loading screens and startup screen in English and Portuguese, rule presets,
  `Resolve.exe` launcher.

[1.3.5]: ../../releases/tag/v1.3.5
[1.3.4]: ../../releases/tag/v1.3.4
[1.3.3]: ../../releases/tag/v1.3.3
[1.3.2]: ../../releases/tag/v1.3.2
[1.3.1]: ../../releases/tag/v1.3.1
[1.3.0]: ../../releases/tag/v1.3.0
[1.2.2]: ../../releases/tag/v1.2.2
[1.2.1]: ../../releases/tag/v1.2.1
[1.2.0]: ../../releases/tag/v1.2.0
[1.1.1]: ../../releases/tag/v1.1.1
[1.1.0]: ../../releases/tag/v1.1.0
[1.0.4]: ../../releases/tag/v1.0.4
[1.0.3]: ../../releases/tag/v1.0.3
