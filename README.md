<p align="center">
  <img src="docs/images/banner.png" alt="Resolve: timed saber combat for Jedi Academy" width="100%">
</p>

<p align="center">
  <b>Timed saber combat for <i>Star Wars Jedi Knight: Jedi Academy</i> multiplayer.</b><br>
  Raise your guard at the right moment, break your opponent's posture, land the decisive blow.
</p>

<p align="center">
  <a href="#install"><img alt="Version 1.3.4" src="https://img.shields.io/badge/version-1.3.4-3FE0FF?style=flat-square"></a>
  <a href="https://github.com/brunomaciel-arch/Resolve/actions/workflows/build.yml"><img alt="Build" src="https://github.com/brunomaciel-arch/Resolve/actions/workflows/build.yml/badge.svg"></a>
  <a href="LICENSE.txt"><img alt="License: GPLv2" src="https://img.shields.io/badge/license-GPLv2-FFB020?style=flat-square"></a>
  <a href="https://github.com/JACoders/OpenJK"><img alt="Built on OpenJK" src="https://img.shields.io/badge/built%20on-OpenJK-F2F6FA?style=flat-square"></a>
  <img alt="Windows and Linux, 64-bit" src="https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20(64--bit)-8899AA?style=flat-square">
  <img alt="English and Portuguese" src="https://img.shields.io/badge/language-EN%20%7C%20PT--BR-8899AA?style=flat-square">
</p>

<p align="center">
  <a href="README.pt-BR.md">Português</a> ·
  <a href="#install">Install</a> ·
  <a href="#how-it-plays">How it plays</a> ·
  <a href="docs/CVARS.md">Settings</a> ·
  <a href="docs/BUILDING.md">Building</a> ·
  <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  <img src="docs/images/duel.webp" alt="A duel filmed in Photo mode: crossed blades, sparks and a counter with the planet behind" width="100%">
</p>
<p align="center"><sub>Filmed with Photo mode (F8). Framing, slow motion and color added in editing.</sub></p>

---

**Resolve** replaces Jedi Academy's automatic saber blocking with **timed blocking**. Hold block
just before the hit and you parry it perfectly; hold it too long and the guard weakens. Stamina gives
way to **Posture**, in the spirit of *Sekiro*: only the defender's bar fills, and a full bar breaks
the guard wide open. Bots and saber NPCs play by the same rules, sabers
have a new blade, trail and RGB colors, and the whole interface (menus,
loading screens, scoreboard and HUD) is new, in English and Portuguese.

Resolve is a game mod on top of [OpenJK](https://github.com/JACoders/OpenJK). It only changes the
`game`, `cgame` and `ui` modules; the engine is untouched, and the mod runs the same on
[EternalJK](https://github.com/JediofFreedom/JoF_EJK).

## Screenshots

<table>
  <tr>
    <td><img src="docs/images/menu_main.jpg" alt="Main menu"></td>
    <td><img src="docs/images/menu_resolve.jpg" alt="Resolve options: rule presets and bot difficulty"></td>
  </tr>
  <tr>
    <td align="center"><sub>Main menu</sub></td>
    <td align="center"><sub>Rule presets and bot difficulty (F7)</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/menu_loading.jpg" alt="Map loading screen"></td>
    <td><img src="docs/images/menu_scoreboard.jpg" alt="Scoreboard"></td>
  </tr>
  <tr>
    <td align="center"><sub>Map loading screen</sub></td>
    <td align="center"><sub>Scoreboard</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/menu_servers.jpg" alt="Server browser"></td>
    <td><img src="docs/images/menu_saber.jpg" alt="Saber customization"></td>
  </tr>
  <tr>
    <td align="center"><sub>Server browser</sub></td>
    <td align="center"><sub>Character: saber, with kyber crystals, styles and trail</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/menu_ingame.jpg" alt="In-game menu over the match"></td>
    <td><img src="docs/images/menu_profile.jpg" alt="Profile tab with the character and the numbers"></td>
  </tr>
  <tr>
    <td align="center"><sub>In-game menu</sub></td>
    <td align="center"><sub>Character: profile</sub></td>
  </tr>
</table>

<p align="center"><img src="docs/images/hud.jpg" alt="The HUD in a perfect block" width="100%"></p>

<sub>Drawn outside the game by the mod's own code (the same programs the tests use), over photos taken in game. In game, the main menu
shows the map's artwork, and the Character menus show your 3D character and saber.</sub>

## How it plays

<p align="center">
  <img src="docs/images/trailer.gif" alt="Gameplay: perfect blocks, a parried attack and saber clashes against a Desann bot" width="100%">
</p>
<p align="center"><sub>Recorded in game against a Desann bot. Color grade, slow motion and depth of field added in editing.</sub></p>

<p align="center"><img src="docs/images/hero_perfect.jpg" alt="A perfect block: 27 ms of guard, heavy guard, +20 posture for the attacker" width="100%"></p>

<p align="center"><img src="docs/images/timing.png" alt="Block timing windows" width="100%"></p>

- **Timed block.** Hold block (right mouse button with the recommended keys). The saber follows the
  incoming swing on its own: aiming does not matter, only timing. Anything from the front or the
  sides (240°) can be blocked; hits from behind always land.
- **Posture.** Defending fills your Posture bar; attacking is free. A perfect block barely costs you
  (+3) and pushes the attacker's posture up (+20) while staggering him for 0.4 s. Posture drains
  again 3 s after the last hit, 5 points per second.
- **Broken posture.** A full bar leaves you open for 1.5 s: no blocking, no attacking, and the next
  hit is a **decisive blow** (+50% damage). The blow shoves you to the side it was going, and 0.6 s
  later you can walk again and try to get away from it. Your bar **stays full** afterwards: 1 s after the
  break it starts to drain, 15 points per second, even while you run or are wounded. Swinging halves that. Get attacked, or
  have your own swing blocked, and it freezes where it was until 3 s go by in peace. With a full bar any gain breaks you again, except a perfect block, which never
  breaks whoever makes it.
- **Blades meet.** On a block, the two sabers really touch: the swing stops for an instant, the sparks and the sound come from
  where they cross, and the body gives way. Only what you see and hear: timing, damage and Posture are the same
  (`rs_contact`, `rs_contactStop`, `rs_contactBody`, in **F7 › Guard and Posture**).
- **You feel the guard.** The view shakes a little with every block, more as your Posture fills up. From 80 on
  your saber hums unevenly, a low beat speeds up and the bar flickers. After a perfect block the blade goes white, a ring
  closes for as long as your counter deals extra damage, and each one in a row sounds a note higher. All optional in
  **F7 › Guard and Posture**.
- **Your guard has a memory.** Letting go and pressing again within 0.4 s after blocking nothing does not renew it: its
  time goes on, with no perfect. Block a saber blow, though, and you can press again at once with a fresh guard, perfect
  included.
- **Heavy guard.** Walking with the walk key while guarding halves the posture cost,
  extends the normal block to 3 s and halves what a poor block lets through (12.5%). Running with the guard
  up slows you to a walk, but without the heavy guard.
- **Swingblock** (as in *Movie Battles II*). Hold block during your own swing and the guard comes up
  the moment the swing ends. Meanwhile kicks and punches from the front do not get through. It does
  not work in the air.
- **Quick attack.** In guard, hold attack too and release block: the swing skips its wind-up
  (costs 10 posture).
- **Counter and disarm.** After a perfect block your next hit within 0.6 s deals 25% more, and they cannot
  raise the guard while the saber arm is thrown back (1.2 s for any number of sabers); a perfect
  against someone above 80 posture knocks the saber out of their hands.
- **Feint.** During a swing, until just before the blade lands (85% of it), the saber key cancels it. Each feint in a row costs more of your
  Posture (4, 8, 12, 16...), and the first swing after one presses the defender a little more.
- **Vary your swings.** Blows in a row in the same direction press less and less: 15, 12, 9, 6. Changing direction brings it
  back to 15.
- **Kick, on its own key, in every style.** After your perfect block it is a choice: strike for more damage, or kick for +15
  Posture and a knockdown. It also knocks down whoever is recovering from a special or at 80 Posture or more; anyone else
  only gets +5 and a nudge. 5 s between kicks, even when they miss, and whoever falls can roll away after 0.4 s.
- **Specials** (lunge, kata, jumping attacks) go through the guard but cost their user 20 posture and
  leave them open for a second. The one against someone on the ground (forward + attack) is free. **Kicks** are stopped by
  the guard.
- **The Force** cannot switch sabers off, and Push only knocks down a player whose posture is 80 or
  higher.
- **Saber Defense 3 blocks Force Lightning**: face it with the guard up, or in a swingblock, and it deals no damage. It
  spends 10 Force points per second; with no Force left, it hurts.

<table>
  <tr>
    <td><img src="docs/images/menu_combat.jpg" alt="Combat tab in the F7 menu"></td>
    <td><img src="docs/images/menu_guard.jpg" alt="Guard and Posture tab in the F7 menu"></td>
  </tr>
</table>

### Fighting styles

With one saber, pick your set in **Character › Saber**: classic (Fast, Medium and Strong),
**Desann + 1**, **Tavion + 1** or **Saber & Blaster Pistol**. The style key only goes through your set, and `/rs_style tavion`
jumps straight to one of its styles.

No combo is endless: Fast, Tavion, two sabers and the staff stop at 5 swings, Desann at 4. Servers can
change that (`rs_combo*`) or go back to the original style rule (`rs_allStyles 0`).

### Saber & Blaster Pistol

A style of its own for one saber: Desann's or Tavion's swings, your choice, with a DL-44 in the left hand. The pistol stays on
the left thigh until you aim.

<p align="center"><img src="docs/images/pistol.webp" alt="Shots from the left hand against a bot that blocks them with two sabers" width="100%"></p>

- **Hold alternate attack** to draw and aim; attack shoots. Let go and it returns to the holster. Pressed during a swing, it
  waits for the swing to end.
- **Faster than the common pistol**: it fires 30% more often, and its shots fly 30% faster.
- **Block** drops the aim and raises the guard at once, with the whole perfect window.
- **The barrel follows the real line of the shot**, and the reticle marks where it lands.
- **Two aiming poses**, seen by everyone, and the camera over either shoulder, in **F7 › Saber & Blaster Pistol**.

<table>
  <tr>
    <td><img src="docs/images/photo_pistol.jpg" alt="The shot leaves the pistol in the left hand, with the saber drawn back"></td>
    <td><img src="docs/images/menu_pistol.jpg" alt="Saber &amp; Blaster Pistol tab in the F7 menu"></td>
  </tr>
</table>

In this style alternate attack is only the aim: no thrown saber. Desann's and Tavion's two-button special only works in private duels, where the pistol stays in the holster. The pistol is not available in private duels, Siege or Jedi Master, and bots do not use it.
Servers can turn it off with `rs_pistolRule 0`.

### Holster

Out of your hand, the saber stays in sight: on the belt, one on each side with two sabers, or across the
back (or behind the waist) with the staff. The hilt follows the body in the ragdoll. Three ways to put it away:

- **Take another weapon.**
- **By itself**: 3 seconds after the blade goes off. Attacking or igniting brings it back at once.
- **Hold the saber key** (`1`): your hands are free. Attack punches and alternate attack kicks
  the way you are moving; tap `1` or block to draw, blade already lit.

A tap on `1` still turns the blade on and off, and mid-swing it is still the feint. Options in **F7 › Effects**.

### Crosshair

**F7 › Crosshair** has the game's crosshairs, 16 new ones and any you install, with size, opacity and your own RGB
color. Crosshair mods in `.pk3` go in `base` or `resolve` and show up by themselves. For your own image, put a PNG or
TGA (transparent, 64x64 or 128x128) in `GameData/resolve/gfx/crosshairs`. The perfect block flash can be around the
screen, on the crosshair, or off.

### Firearms

Hold block (right button) to **aim**. While aiming, attack shoots and alternate attack is each gun's special shot. Without
aiming the gun stays lowered: attack punches and alternate attack kicks. Aiming slows you to a walk, like the saber guard.

- **Light zoom**, an over-the-shoulder camera in third person, and a **reticle for each gun**. It opens in the
  air, or before you slow down, as far as the shot can stray (3 degrees), and shows the charge of held shots. Standing or
  walking, shots fly as they do in JKA.
- **Perfectly returned shots**: with the guard up for less than 150 ms, the shot goes back with 50% more damage. With
  **Saber Defense 3 it flies to your crosshair**, every one of them. With 1 and 2, only the first of each guard does. Outside
  that window it goes where Jedi Academy sends it.
- **Blocking shots costs Posture**: a fifth of their damage, nearly three times that once the guard is in the red, and half
  in the heavy guard. One second of fire never costs more than one saber blow.
- **Holsters by itself**: 8 seconds without aiming or shooting and the pistol goes to the leg, bigger guns to the back.
  Aiming brings it back at once.
- **HUD**: name, segmented ammo and a strip for weapons, Force powers and items in the Resolve style.

<p align="center"><img src="docs/images/menu_guns.jpg" alt="Firearms tab in the F7 menu" width="80%"></p>

Grenades, mines, emplaced guns and vehicles work as in JKA. Bots aim and shoot by the same rule. Options in
**F7 › Firearms**; the server turns the rule off with `rs_gunAim 0`.

### Private duels

A private duel takes place in **a dimension of its own**: the same map, only for the two who accepted. Nobody else's
bodies, blades, shots, Force or sounds get in, and several duels can run at once. Challenge with your saber out, as in
Jedi Academy; it takes **5 seconds without fighting** before you can challenge or accept.

<p align="center"><img src="docs/images/duel_dimension.webp" alt="A private duel in its own dimension: one white saber against two" width="100%"></p>

- **Outside**, you see the duelists and walk through them, so you can watch from up close without getting in the way.
  You can also make them translucent or hide them, with their sounds.
- **Both start with full health**: it fills up during the countdown, and nobody can be hurt until the duel begins (`rs_duelHeal`).
- **The winner** returns with full health and Force, the shield from before the duel and clean Posture. A canceled duel
  (too far apart, or someone left) gives both the health and shield they had.
- **Bots accept**, even in the middle of a fight with them.
- The screen shows the change of dimension, what each one is for, and your **score** against that opponent.
- **The glow** around the two of you during the duel can be turned off.
- **Automatic chat messages** when you join the server and when you start, win or lose a duel. `{name}` becomes your
  opponent's name. Empty by default.

<p align="center"><img src="docs/images/menu_duels.jpg" alt="Duels tab in the F7 menu" width="80%"></p>

It is all in the **Duels tab** of the F7 menu, or in the console: `/rs_duelView 0-2`, `/rs_msg win Good fight, {name}!`.
Server: `/rs_duelIsolate`, `/rs_duelHeal`, `/rs_duelCalm`, `/rs_duelDistance`.

### Arena

A third dimension, for a group: the same map, only with **those who came in**. The Main one can't see, hear or hit it, and
`/rs_dim` takes you there and back. FFA and Team FFA.

- **With bots**: they stay where they are until you bring them. `/rs_dim arena 3` brings the three nearest, and
  `/rs_dim main 32` takes every bot back.
- **Not an escape**: it takes 5 seconds without fighting another player (`rs_arenaCalm`).
- A duel started in the Arena ends in the Arena. NPCs stay in the Main dimension.

Also in **F7 › Arena**, and you can bind a key to it. Server: `/rs_arena`, `/rs_arenaCalm`, `/rs_arenaBots`.

### Profile

**Character › Profile** shows your numbers: kills, duels won out of the total, perfect blocks and best streak, then deaths,
kills per death, decisive blows, returned shots that hit, best duel streak and duels won without losing health. See
everything, only players or only bots. Kills and duels also show in the main menu, next to your name.

They are saved on your computer and only you can see them. **Reset numbers** clears them.

### Grapple

Hold `G` to throw a hook where you aim: a wall, a ledge or a player up to 3000 units away. It pulls you there much faster
than running, slows down on arrival, and you hang for as long as you hold the key.

<p align="center"><img src="docs/images/photo_grapple.jpg" alt="Flying into a hall after letting go of the hook" width="100%"></p>

- Let go halfway to keep the momentum, or jump to hop onto the ledge. Landing after it does not hurt.
- On a player, it lets go by itself a few steps away, already slow.
- It needs **3 seconds without fighting**, lets go when you attack, block or get hit, and does not work in duels or while
  carrying a flag: it is for reaching a fight, not for leaving one.

Server: `/rs_grapple 0-2` (2 = also in duels), `/rs_grappleRange`, `/rs_grappleSpeed`, `/rs_grappleCalm`.

### Controls

| Action | Recommended key |
|---|---|
| Block with the saber / aim with a gun (hold) | Right mouse button |
| Alternate attack (saber throw, staff included) / special shot / aim the pistol in Saber & Blaster Pistol (hold) | Mouse wheel button |
| Kick | `X`, if it is free |
| Feint / saber on-off / put away (hold) | `1` |
| Saber style | `L` |
| Walk (heavy guard) | `Shift` |
| Grapple (hold) | `G` |
| Resolve menu | `F7` |
| Photo mode | `F8` |

Apply them once in **Settings › Keys › RESOLVE › Use recommended keys**.

### Bots

<p align="center"><img src="docs/images/hero_clash.jpg" alt="Blades locked against Desann" width="100%"></p>

Bots and saber NPCs block with timing too, with a deliberate error that depends on their skill:
**Apprentice**, **Knight**, **Master** and **Grand Master** (`/addbot <name> 5`). Bots fight like
duelists: they keep their distance, step in when you open up, feint when you raise your guard too
early, see through your feints at high skill and use swingblock to recover their guard. Skill follows
the `/addbot` level, or can be fixed with `/rs_botSkill 1-4`.

They also block shots, and shots cost them Posture too. An Apprentice holds on until the guard breaks. The others
stop before that and dodge until their Posture recovers (`/rs_botShots 0` turns it off). With high Posture they back off along
the walls, and fight when there is no way out. They raise the guard against Force Lightning, or step aside.

### Saber look, trail and color

<table>
  <tr>
    <td><img src="docs/images/menu_saber_rgb.jpg" alt="Saber menu with two sabers, each with its own RGB color"></td>
    <td><img src="docs/images/menu_effects.jpg" alt="Effects tab: blade, trail, dismemberment, ragdoll and holster"></td>
  </tr>
  <tr>
    <td align="center"><sub>Your own RGB color for each saber</sub></td>
    <td align="center"><sub>F7 › Effects</sub></td>
  </tr>
</table>

<p align="center"><img src="docs/images/trail.jpg" alt="The two saber trails, Resolve and Precise, in blue and in a custom RGB color" width="100%"></p>
<p align="center"><sub>The two trails in the same swing, drawn outside the game by the mod's own code.</sub></p>

White core, colored glow and a bright fan with a glowing edge on every swing, in the style of the SFX
Sabers family. The trail lasts a fixed time, so it looks the same at 60 or 250 FPS, and only swings
draw it.

- **Trail** (**Character › Saber** or **F7 › Effects**): **Resolve**, a wide and soft fan (18 ms);
  **Precise**, short and sharp on every edge, the blade itself stretched along the swing (10 ms);
  **Classic**, the original JKA blade and trail; or none. The length has its own slider.
- **Color**: each color is a kyber crystal, and the rainbow one opens **RGB sliders for your own blade
  color**, one set per saber, seen by the other players too. Team games keep red and blue.
- **Console**: `/rs_trail 0-3`, `/rs_rgb1 00FFC8`, `/rs_rgb2`, `/rs_bladeGlow`, `/rs_bladeCore`.

### Ragdoll and dismemberment

Bodies go limp and are thrown by the blow that killed them, harder on a decisive blow (human skeletons
only, and nobody collides with a body). Saber kills can cut limbs, head or torso, with a glowing cut
that cools down and no blood. Both are on by default; **F7 › Effects** has the options, and servers have
`rs_dismember`, `rs_dismemberChance` and `rs_deathPush`.

### Camera and Photo mode

<table>
  <tr>
    <td><img src="docs/images/photo_guard.jpg" alt="White saber held against a red one, seen from below"></td>
    <td><img src="docs/images/photo_block.jpg" alt="The red blade stopped by the guard"></td>
  </tr>
  <tr>
    <td><img src="docs/images/photo_parry.jpg" alt="A running attack caught by the white saber"></td>
    <td><img src="docs/images/photo_window.jpg" alt="The same duel from behind, in front of the window"></td>
  </tr>
  <tr>
    <td><img src="docs/images/photo_duel_white.jpg" alt="Orange, purple and white sabers in a private duel"></td>
    <td><img src="docs/images/photo_duel_close.jpg" alt="The white blade held against two sabers"></td>
  </tr>
  <tr>
    <td><img src="docs/images/photo_pistol_far.jpg" alt="Pistol shot crossing the courtyard"></td>
    <td><img src="docs/images/photo_holdout.jpg" alt="White blade drawn back in front of the temple"></td>
  </tr>
</table>
<p align="center"><sub>Taken with Photo mode, with light color grading.</sub></p>

**Esc › Camera** opens a side panel with the game in view: distance, height, shoulder, angle, tilt,
field of view and smoothing, with Standard, Shoulder, Cinematic and Duel presets (`/rs_cam ombro`).
Servers cap distance and shoulder (`rs_camMaxRange`, `rs_camMaxSide`).

**Photo mode** (`F8` or `/rs_photo`) hides the interface and frees the camera: fly through the scene
or orbit any character, change the lens and roll, add color filters, vignette, film grain, letterbox
and studio lights, hide characters, save framings and take clean JPG or PNG photos. Time is yours:
the scene starts paused in demos and against bots, `P` plays and pauses, `.` and `,` step a frame
forward and back in a demo, and `Z`/`X` set the speed from 1/8x to 4x. `V` records a video from the frame on
screen, `P` pauses the recording and `V` finishes it into a single AVI, with a free smooth camera or along
a path of points. On other people's servers the game goes on, the camera stays close to you and the server
can turn the mode off (`rs_photoOnline 0`).

### Server

<table>
  <tr>
    <td><img src="docs/images/menu_server.jpg" alt="Server menu: players and what the staff can do"></td>
    <td><img src="docs/images/menu_server_accounts.jpg" alt="Server menu: staff accounts"></td>
  </tr>
</table>

**Esc › Server** has everything to run a server from inside the game, and every button is also a command (`/rs_admin` lists them).

- **Accounts by invite**, with three levels. Moderators warn, mute, freeze, kick and forbid someone from dueling. Admins also ban,
  change maps, add bots, and become invincible or invisible to everyone but the staff. Owners also edit the combat rules and look after the accounts. Passwords are never sent or stored.
- **Penalties** with a time and a reason that survive map changes, restarts and new names.
- **Another version of Resolve only watches**, and whoever does not have the mod cannot stay (`rs_needMod`).
- **The rules stay with the staff** unless they decide to show them (`rs_infoPublic`).
- **Players** can call the staff (`/rs_report`) and hide someone just for themselves (`/rs_ignore`).
- Chat antispam, welcome message, idle players to spectator and map rotation by number of players.

**Your own 24-hour server:** the `server` folder of the zip installs it on a Linux VPS with one script, or opens it on your PC. It
reopens after a crash, backs up accounts and settings every day and updates with one command. Guide:
[README_SERVER.txt](resolve-assets/server/README_SERVER.txt).

## Install

**Requirements**

- *Star Wars Jedi Knight: Jedi Academy* (Steam, GOG or CD).
- A recent **64-bit** build of [OpenJK](https://github.com/JACoders/OpenJK/releases) or
  [EternalJK](https://github.com/JediofFreedom/JoF_EJK/releases). The 32-bit builds will not load the
  mod.
- Online, the server and every player need Resolve. OpenJK and EternalJK can play together.

**Windows**

1. Download `RESOLVE-1.3.4.zip` from the [Releases](../../releases) page.
2. Extract OpenJK (or EternalJK) into the game's `GameData` folder (Steam: right-click the game › Manage › Browse
   local files).
3. Copy the `resolve` folder and `Resolve.exe` into `GameData`.
4. Start the game with **Resolve.exe**. With both OpenJK and EternalJK in the folder it asks which one to
   use (hold Shift while opening it to change). Without it: `openjk.x86_64.exe +set fs_game resolve` or
   `eternaljk.x86_64.exe +set fs_game resolve +set fs_globalcfg 0`.
5. First time: **Settings › Keys › RESOLVE › Use recommended keys**.

**Linux:** put the `resolve` folder next to OpenJK's `base` folder and start
`openjk.x86_64 +set fs_game resolve` (on EternalJK, also `+set fs_globalcfg 0`).

On EternalJK only its engine is used: EternalJK's own menus, HUD and features do not show up inside
Resolve.

The release zip also contains `LEIAME.txt` / `README.txt` with every option and command.

## Configuration

- **F7** (or `/rs_menu`) opens the Resolve menu: rule presets (Training, Standard, Hardcore), HUD,
  bots and keys.
- Every rule is a server cvar (`rs_*`). `/rs_info` shows the current values and explains each one; on other people's servers, only if
  the staff allows it.
  The full list is in [docs/CVARS.md](docs/CVARS.md).
- **`GameData\resolve\resolve.cfg`** (Windows, starting with **Resolve.exe**) keeps your keys, video, sound and mod options in
  one file, the same for OpenJK and EternalJK. Resolve.exe hands it to the engine before the window opens and brings your
  changes back when you quit. Edit it with the game closed, or copy it to another PC. When updating, copy the new files over
  the old ones instead of deleting the folder. Started without Resolve.exe, each engine uses only its own file.
- `/rs_debug 1` prints every block result in the console (2 also shows the bots' decisions).
- `/rs_enable 0` turns the mod off and brings back Jedi Academy's original combat.

## Building from source

```sh
sh resolve-assets/build.sh
```

This configures and builds the modules for Linux and Windows (MinGW), runs the test suites and writes
`dist/RESOLVE-<version>.zip`. See [docs/BUILDING.md](docs/BUILDING.md) for the details and the
requirements.

## Repository layout

| Path | What is there |
|---|---|
| `codemp/game/rs_*`, `bg_resolve.c` | Combat rules, posture, bots (server and shared movement code) |
| `codemp/cgame/cg_resolve_*` | HUD, loading screen, scoreboard, Photo mode, saber blade and trail, ragdoll, holster, firearms |
| `codemp/ui/rs_draw.c` | Drawing library shared by HUD and menus |
| `codemp/ui/ui_rs_paint.c`, `ui_rs.c`, `ui_resolve.c` | Menus, languages and commands |
| `codemp/game/rs_admin.c`, `codemp/cgame/cg_resolve_admin.c`, `codemp/ui/ui_rs_server.c` | Server administration |
| `resolve-assets/server/` | Dedicated server kit |
| `resolve-assets/` | Menu, font and art generators, `pk3` contents, docs, launcher and packaging |
| `tests/resolve/` | Test suites and preview renderers that run outside the game |
| `docs/` | Cvar reference, build guide, images and OpenJK's original docs |

Every change to OpenJK's files is marked with a `RESOLVE:` comment.

## Roadmap

- **1.3:** servers. Private isolated duels, the Arena and server administration are in; next, more blade styles and emotes.
- **1.4:** single player. The Resolve combat in the campaign first, then enemies and bosses, firearms and effects,
  and last its own menus and Photo mode.

## Credits

- **Bruno "Peregrino" Maciel** · SDG: design, direction and testing.
- [OpenJK](https://github.com/JACoders/OpenJK) and its contributors; Raven Software for releasing the
  Jedi Academy source code under GPLv2.
- Fonts under the SIL Open Font License 1.1: [Rajdhani](https://fonts.google.com/specimen/Rajdhani)
  (Indian Type Foundry), [Inter](https://rsms.me/inter/) (The Inter Project Authors) and
  [JetBrains Mono](https://www.jetbrains.com/lp/mono/) (JetBrains).
- Inspired by *Sekiro: Shadows Die Twice* (posture), *Movie Battles II* (swingblock) and the SFX Sabers
  family of mods (saber look). The holster started from the idea in
  [Jedi of Freedom's EternalJK](https://github.com/JediofFreedom/JoF_EJK) (lumaya and JoFKypdurron), and so did the
  duels in their own dimension and the grapple, which JA+ and EternalJK already had.

## License

Resolve's code is released under the **GNU General Public License v2**, like OpenJK and the Jedi
Academy source code ([LICENSE.txt](LICENSE.txt)). The fonts keep their own license (SIL OFL 1.1,
in `resolve-assets/fonts/src`).

*Star Wars* and *Jedi Academy* are trademarks of their respective owners. Resolve is a non-commercial
fan project, not affiliated with or endorsed by Lucasfilm, Disney, Activision or Raven Software.
