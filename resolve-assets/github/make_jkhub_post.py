"""
RESOLVE - texto completo para o JKHub, em ingles, a partir de uma fonte so.

Escreve resolve-assets/docs/ANUNCIO_JKHUB.txt (BBCode, para colar no editor) e, com uma pasta
no argumento, tambem post_jkhub.html (pagina para abrir no navegador, copiar tudo e colar no
editor do JKHub, que guarda titulos, listas e imagens).

    python3 resolve-assets/github/make_jkhub_post.py [pasta]
"""
import base64
import html
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
RAW = "https://raw.githubusercontent.com/brunomaciel-arch/Resolve/main/docs/images/"
REPO = "https://github.com/brunomaciel-arch/Resolve"

# marcas: "# titulo", "## subtitulo", "- item", "! imagem", linha comum; **negrito**, `codigo`, [texto](link)
POST = r"""
! banner.png
**Resolve** rebuilds Jedi Academy's multiplayer combat around timing. You block by raising your guard at the right moment, wear down your opponent's **Posture** in the spirit of *Sekiro*, and finish with a decisive blow. Bots and saber NPCs play by the same rules.
Around that combat it brings its own rules for firearms, a new saber look with RGB colors, ragdoll and dismemberment, a full Photo mode with video recording, and a new interface for every menu you use, in English and Portuguese.
It runs on **OpenJK** and **EternalJK** (64-bit, Windows and Linux) with the engine untouched, and players on both can share a server.
**Download:** [github.com/brunomaciel-arch/Resolve/releases]({repo}/releases)
**Source code, full settings list and build guide:** [github.com/brunomaciel-arch/Resolve]({repo})
! trailer.gif

# Saber combat

## Timed blocking
! timing.png
Hold block (right mouse button with the recommended keys). What happens depends on how long your guard has been up when the hit lands:
- **Perfect** (up to 150 ms): no damage. The attacker is staggered for 0.4 s and gains 20 posture; you gain only 3.
- **Normal** (up to 2 s): no damage, but you gain 15 posture.
- **Poor** (longer than that): 25% of the damage gets through and you gain 40 posture.
- **No spamming:** releasing and pressing again too fast gives no perfects.
The saber follows the incoming swing on its own, so blocking is about timing and not aim. The guard covers 240 degrees: the front and the sides. Hits from behind always land.

## Posture
- **Blocking fills your bar, and regular attacks are free.** Being perfectly blocked, clashes, quick attacks and special moves also add to it. It starts to drain 3 s after the last hit, 5 points per second, slower while you run or attack and when you are low on health.
- **A full bar breaks your guard:** you are open for 1.5 s, with no blocking, attacking or Force, and the next hit is a **decisive blow** with 50% more damage. The blow shoves you to the side it was going, and after 0.6 s you can walk again and try to get away. Your bar stays full, starts to drain 1 s later at 15 points per second, and freezes for 3 s whenever you are attacked or your own swing is blocked. With a full bar any gain breaks you again, except your own perfect block.
- **Blades meet:** on a block, the two sabers really touch, with sparks and sound where they cross, a short pause and a recoil of the whole body. All optional.
- **You feel the guard:** the view shakes a little with each block, more as your Posture fills up. From 80 on, your saber hums unevenly and a low beat speeds up. All optional.
- **Heavy guard:** guarding while you walk with the walk key halves the posture cost, stretches the normal block to 3 s and lets only 12.5% through on a poor block. Running with the guard up slows you to a walk.
! menu_combat.jpg
! menu_guard.jpg

## Attack and defense tools
! hero_perfect.jpg
- **Counter:** after a perfect block, your next hit within 0.6 s deals 25% more damage, and they cannot raise the guard while the saber arm is thrown back.
- **Disarm:** a perfect block against someone above 80 posture knocks the saber out of their hands.
- **Swingblock** (as in Movie Battles II): hold block during your own swing and the guard comes up the moment it ends. Meanwhile, kicks and punches from the front do not get through.
- **Quick attack:** in guard, hold attack too and release block. The swing skips its wind-up, for 10 posture.
- **Feint:** during a swing, until just before the blade lands, the saber key cancels it. Each feint in a row costs more of your posture: 4, 8, 12, 16.
- **Vary your swings:** blows in a row in the same direction press less and less, 15, 12, 9, 6. Changing direction brings it back to 15.
- **Kick, on its own key, in every style:** after your perfect block, strike for more damage or kick for +15 posture and a knockdown. 5 s between kicks, and whoever falls can roll away.
- **A guard with a memory:** tapping block at nothing does not renew it. Block a saber blow, and you can press again at once with a fresh guard, perfect included.
- **Interrupt and clash:** hitting someone during their swing cancels it. Two swings that meet cancel each other and cost both players 10 posture.
- **Special moves** go through the guard, but cost their user 20 posture and leave them open for 1 s.
- **Kicks and punches** are stopped by the guard, and kicks only knock down someone who just took a perfect block, is recovering from a special or has 80 posture or more.
- **The Force** cannot switch sabers off, and Push and Pull only knock down players at 80 posture or more.

## Fighting styles
- With one saber, choose your set: classic (Fast, Medium, Strong), **Desann + 1**, **Tavion + 1** or **Saber & Blaster Pistol**. The style key goes through your set, and `/rs_style tavion` jumps straight to a style.
- **No endless combos:** Fast, Tavion, two sabers and the staff stop at 5 swings, Desann at 4. Medium and Strong keep the limits they had.

## Holster and free hands
- The hilt stays in sight when it is not in your hand: on the belt, one on each side with two sabers, or across the back (or behind the waist) with the staff.
- It goes there when you take another weapon, 3 s after the blade goes off, or when you hold the saber key.
- **With free hands**, attack punches and alternate attack kicks in the direction you are moving, even in the air.

# Bots that duel
! hero_clash.jpg
- Bots and saber NPCs block with timing, with a deliberate error by skill. NPCs go up to Master, and bots have four levels: **Apprentice, Knight, Master** and **Grand Master** (`/addbot <name> 5`).
- They learn the rhythm of each saber style as you fight.
- They keep their distance, circle, step in when you open up and back off at high posture.
- They feint when you guard too early, see through your feints at high skill, and use swingblock to recover their guard.
- They block shots too. From Knight up, they stop before their Posture breaks and dodge until it recovers.
- Skill follows the `/addbot` level, or you can fix it with `/rs_botSkill 1-4`.

# Private duels in their own dimension
! duel_dimension.gif
- **The duel takes place in its own dimension:** the same map, only for the two who accepted. Nobody else's bodies, blades, shots, Force or sounds get in, and several duels can run at once.
- **Both start with full health:** it fills up during the countdown, and nobody can be hurt until the duel begins.
- **Watch without getting in the way:** outside, you see the duelists and walk through them. You can also make them translucent or hide them, with their sounds.
- **5 seconds without fighting** before you can challenge or accept.
- **The winner** returns with full health and Force. A canceled duel gives both the health and shield they had.
- **Bots accept**, even in the middle of a fight with them.
- The screen shows the change of dimension and your **score** against each opponent.
- **Automatic chat messages** when you join the server and when you start, win or lose a duel (`/rs_msg`).
! menu_duels.jpg

# Arena
- **A dimension for a group:** the same map, only with those who came in. The Main one can't see, hear or hit it. `/rs_dim` takes you there and back, in FFA and Team FFA.
- **With bots too:** they stay where they are until you bring them. `/rs_dim arena 3` brings the three nearest, and `/rs_dim main 32` takes them back.
- It takes 5 seconds without fighting another player: it is not an escape.

# Your profile
! menu_profile.jpg
- Kills, duels won, perfect blocks, streaks, decisive blows, returned shots that hit and more, against players, bots or both. In Character > Profile, with kills and duels also in the main menu. Saved on your computer, and only you can see it.

# Grapple
! photo_grapple.jpg
- **Hold G** to be pulled to the wall, ledge or player you aim at, much faster than running. Let go to keep the momentum, or jump to hop onto a ledge.
- It needs 3 seconds without fighting, lets go when you attack, block or get hit, and does not work in duels: it is for reaching a fight, not for leaving one.

# Firearms
! menu_guns.jpg
- **Hold block to aim.** While aiming, attack shoots and alternate attack is the gun's special shot. With the gun lowered, attack punches and alternate attack kicks.
- **Aiming slows you to a walk**, like the saber guard. Shots stray up to 3 degrees while you are still running or in the air; standing or walking, they fly as in the original game.
- **Light zoom and an over-the-shoulder camera**, with a reticle for each gun that shows the real spread and the charge of held shots.
- **The crosshair marks where the shot will really land**, even with the camera over the shoulder.
- **Returned shots:** deflect one inside the perfect window and it goes back with 50% more damage. With Saber Defense 3 it flies to your crosshair; with 1 and 2, only the first shot of each guard does.
- **Blocking shots costs Posture**, in proportion to their damage, and more once the guard is in the red. One second of fire never costs more than one saber blow.
- **Automatic holster:** after 8 s unused, the pistol goes to the leg and bigger guns to the back. Aiming brings them back at once.
- Bots follow the same aiming rule. Grenades, mines, emplaced guns and vehicles work as in the original game.

# Saber & Blaster Pistol
! pistol.gif
! photo_pistol.jpg
- **A fighting style of its own**, for one saber: Desann's or Tavion's swings, your choice, with a DL-44 pistol in the left hand.
- **Hold alternate attack** to draw the pistol and aim, and attack to shoot. Let go and it returns to the holster on the left thigh. In this style that button only aims: no thrown saber and no two-button special. Both work in private duels, where the pistol stays in the holster.
- **Faster than the common pistol:** it fires 30% more often, and its shots fly 30% faster.
- **Block drops the aim and raises the guard at once**, with the whole perfect window.
- **The barrel follows the real line of the shot**, and the reticle marks where it lands.
- Two aiming poses, seen by everyone, and the camera over either shoulder.
- Not available in private duels, Siege or Jedi Master, and bots do not use it.
! menu_pistol.jpg

# Saber look
! trail.jpg
- **New blade:** white core and colored glow, in the style of the SFX Sabers family, with sliders for both.
- **Three trails:** Resolve (a wide, soft fan), Precise (short and sharp, the blade stretched along the swing) and Classic (the original), or none. They last a fixed time, so they look the same at 60 or 250 FPS.
- **Your own RGB color for each saber**, seen by the other players. Anyone without the mod sees the closest standard color, and team games keep red and blue.
- **Kyber crystals** in place of the color list in the saber menu.
! menu_saber_rgb.jpg

# Ragdoll and dismemberment
- Bodies go limp and are thrown by the blow that killed them, harder on a decisive blow (human skeletons only).
- Saber kills can cut limbs, head or torso. The cut glows and cools down, with no blood.
- Both are on by default, and can be turned off in F7 > Effects or by the server.

# Photo mode and camera
! photo_guard.jpg
! photo_window.jpg
! photo_duel_white.jpg
! photo_duel_close.jpg
! photo_holdout.jpg
## Photo mode (F8 or /rs_photo)
- **Free camera** with collision, or orbit around any character, with lens in mm and roll.
- **Image:** eight color filters, vignette, film grain, letterbox from 2.39:1 to vertical 9:16, composition guides, blade glow and up to three studio lights.
- **Scene:** hide yourself or the others, save three framings, and take clean JPG or PNG photos.
- **Time is yours:** a real pause in demos and against bots, speed from 1/8x to 4x, and frame by frame forward. In demos, also frame by frame backward.
- **Video:** `V` records from the frame on screen, `P` pauses and resumes, and `V` finishes it into a single AVI. Use a smoothed free camera or a path of up to 16 points.
- On other people's servers the game goes on, the camera stays close to you, and the server can turn the mode off.
## Camera settings (Esc > Camera)
Distance, height, shoulder, angle, tilt, field of view and smoothing, changed with the game in view. There are four presets: Standard, Shoulder, Cinematic and Duel.

# New interface
! menu_main.jpg
! menu_ingame.jpg
! hud.jpg
- **HUD:** guard ring around the crosshair (white while the perfect window lasts), Posture bar, result labels, posture over your opponents' heads, one sound per result and segmented ammo. The original HUD is one option away.
- **Training mode** shows the exact timing of every block, and there is a **colorblind mode**.
- **Menus:** main menu, servers, create game, quick game, character (3D preview, saber and Force powers), team, votes, settings, keys, demos and pop-ups, all redrawn. Sharp text at any resolution, and nothing stretches on widescreen.
- **Connection and loading screens** with the server's rules and combat tips, and a new **scoreboard**.
- **Crosshair picker:** the game's crosshairs, 16 new ones and any you install, with size, opacity and your own color. Crosshair mods in .pk3 show up by themselves, and so do PNG or TGA files placed in `resolve/gfx/crosshairs`.
- **Custom characters:** installed models show up in the list, even without an icon.
- **English and Portuguese**, switched on the spot.
! menu_servers.jpg
! menu_scoreboard.jpg

# For servers
- Every rule is an `rs_*` cvar, and `/rs_info` shows and explains the current values. The [full list]({repo}/blob/main/docs/CVARS.md) is on GitHub.
- **Three rule presets** in the F7 menu: Training (250 ms perfect window, easier bots, timings on screen), Standard and Hardcore (100 ms window, slower recovery, decisive blow +75%).
- Each part can be turned off on its own: aiming rule, styles, free hands, dismemberment, online Photo mode and more.
- `/rs_enable 0` brings back the original combat.

# Requirements and install
- Star Wars Jedi Knight: Jedi Academy.
- A recent **64-bit** build of [OpenJK](https://github.com/JACoders/OpenJK/releases) or [EternalJK](https://github.com/JediofFreedom/JoF_EJK/releases). The 32-bit builds will not load the mod.
- Online, the server and every player need the same version of Resolve.
## Windows
+ Extract OpenJK or EternalJK into the game's `GameData` folder.
+ Copy the `resolve` folder and `Resolve.exe` from the download into `GameData`.
+ Start the game with **Resolve.exe**. If both engines are there, it asks which one to use.
+ The first time, open **Settings > Keys > RESOLVE > Use recommended keys**.
## Linux
Put the `resolve` folder next to `base` and start `openjk.x86_64 +set fs_game resolve`. On EternalJK, add `+set fs_globalcfg 0`.
## Recommended keys
- **Right mouse button:** block with the saber, aim with a gun (hold)
- **Mouse wheel button:** saber throw, special shot
- **X:** kick, if the key is free
- **1:** feint, saber on and off, put the saber away (hold)
- **L:** saber style
- **Shift:** walk (heavy guard)
- **G:** grapple (hold)
- **F7:** Resolve menu
- **F8:** Photo mode
Full instructions are in README.txt (English) and LEIAME.txt (Portuguese) inside the download.

# Version history
1.0.3 was the first public release. 1.0.0 to 1.0.2 were test builds.
## 1.3.5
- Linux: the game and the dedicated server now open on Ubuntu 22.04 and Debian 12. Nothing changes on Windows, and 1.3.4 and 1.3.5 play together.
## 1.3.4
- Server administration inside the game: staff accounts by invite (moderator, admin, owner), a Server menu and the /rs_admin commands.
- Mute, freeze, kick, ban or forbid someone from dueling, with a time and a reason that survive restarts and new names.
- Admins can become invincible, or invisible to everyone but the staff.
- The combat rules belong to the server's owner, who decides whether players can see them.
- /rs_report calls the staff, and /rs_ignore hides someone just for you.
- Chat antispam, welcome message, idle players to spectator and map rotation by number of players.
- A dedicated server kit: one-script installer for a Linux VPS, and scripts that reopen, back up and update the server.
- "Posture broken" over other players no longer shows through walls or from far away.
## 1.3.3
- The whole HUD and every menu redrawn, sharp from 640x480 to 4K, with a vehicle HUD that shows the game's own 3D models.
- Blades meet on a block: the sabers touch, with sparks and new sounds where they cross, a short pause and a recoil of the whole body.
- A poor block lets 25% of the damage through instead of half, and a heavy guard 12.5%.
- Posture recovers at 5 points per second instead of 3.
- Private duels start with full health for both.
- The Posture bar and name no longer give away someone hidden by Mind Trick or cloaking, unless you use Force Sense.
- One settings file, resolve.cfg, shared by OpenJK and EternalJK when you start with Resolve.exe.
## 1.3.2
- Kicks have their own key and work in every style. After your perfect block they add 15 posture and knock down; whoever falls can roll away after 0.4 s, diagonals included.
- The staff can be thrown, with both blades lit and the damage of a single saber.
- Feints work up to 85% of the swing and cost posture: 4, 8, 12, 16 in a row. The next swing presses a little more.
- Swings in a row in the same direction press less: 15, 12, 9, 6.
- Letting go and pressing block again no longer renews a guard that blocked nothing. After blocking a saber blow, the next press is free, perfect included.
- The heavy guard now needs the walk key; standing still keeps the faster recovery.
- Posture recovers more slowly: after 3 s, 3 points per second.
- A broken guard leaves you open for 1.5 s instead of 3.
- A broken guard no longer empties your bar: 1 s after the break it falls 15 points per second, even when wounded, or half that while you swing. Being attacked, or having your swing blocked, freezes it for 3 s.
- Bots use all of it: they vary their swings, bait with feints and choose between striking and kicking.
- Saber Defense 3 blocks Force Lightning from the front, spending Force.
- Fixed: the camera could spin in the Shoulder and Cinematic presets.
- Fixed: bots with high posture walked backwards into walls. They now go along them, or fight when cornered.
- More FPS with many bots: settled bodies are no longer calculated and only the nearest sabers light the scene.
- New Combat tab in the F7 menu, with a switch for each rule.
## 1.3.1
- Shots blocked in the perfect window fly to your crosshair: all of them with Saber Defense 3, the first of each guard with 1 and 2.
- Breaking a guard shoves the player to the side of the blow. After 0.6 s they can walk again and try to escape the decisive blow.
- The guard has weight: camera shake, unstable saber sound and flickering bar from 80 Posture on.
- Perfect block cues: white blade, a closing ring for the counter and a rising tone for each one in a row.
- Arena: a second dimension of the map for whoever comes in, bots included.
- Profile tab with your numbers, and kills and duels won in the main menu.
- Fixed blurry, stretched text below 960 lines on OpenJK and at any resolution on EternalJK.
- Borderless full screen and current resolutions in Settings > Display, and the screenshot key works with a menu open.
- Fixed: in Saber & Blaster Pistol, alternate attack held together with attack started a special instead of aiming. The special now works only in private duels in that style.
- The pistol of Saber & Blaster Pistol is now 30% faster than the common one, in rate and shot speed.
- Fixed: after letting go of the grapple, the character could look crouched in the air.
## 1.3.0
- Private duels in their own dimension: nobody outside can hit, push or get in the way, and several duels run at once.
- Outside a duel, you see the duelists and walk through them, or make them translucent or hidden.
- Challenging or accepting takes 5 seconds without fighting.
- The winner also gets back full Force and the shield from before; a canceled duel restores both players.
- Change of dimension on screen, score against each opponent, automatic chat messages and a Duels tab in the F7 menu.
- Grapple: hold G to be pulled to where you aim, out of combat only.
- Whoever is perfectly blocked cannot raise the guard while the saber arm is thrown back.
- The opening after a perfect block lasts the same for one saber, two sabers and staff.
- Blocking shots costs Posture, and the pistol of Saber & Blaster Pistol is 20% faster.
- Bots and saber NPCs block shots, without letting their Posture break from Knight up.
- The glow on the two duelists is optional.
- Fixed: many defended swings did not cost Posture. Every swing now counts exactly once, thrown sabers included.
- Fixed: the guard now follows the incoming swing before it lands, and counter and decisive bonuses apply to the whole swing.
- Fixed: a swing started before accepting a duel could hit during the countdown.
- Fixed: a duelist who became a spectator could leave the other one stuck in the duel.
## 1.2.2
- New fighting style: Saber & Blaster Pistol, with Desann's or Tavion's swings and a pistol in the left hand.
- New Saber & Blaster Pistol tab in the F7 menu, with two aiming poses and the camera shoulder.
- Fixed: on long frames, the mod's rules could read buttons they had already used in the same frame.
## 1.2.1
- Fixed: in the crosshair and character lists, the image that lit up and was chosen could be a different one from the one under the mouse.
- Those lists now scroll by whole rows and answer to the four arrow keys.
## 1.2.0
- Firearms: aiming with block, punches and kicks with the gun lowered, zoom, reticles, spread while running, automatic holster, weapon HUD and a Firearms tab.
- Shots returned within the perfect window do 50% more damage.
- Photo mode: real pause, frame by frame in both directions, slow motion, and video you can pause and resume.
- Fixed: the Demos menu was empty, recordings stopped as soon as they started, and demos did not really pause in Photo mode.
## 1.1.1
- Kicks with free hands, the Crosshair tab and a choice of perfect block flash (screen edge, crosshair or off).
- The crosshair is no longer stretched on widescreen.
- Fixed: many custom characters were missing from the character list.
## 1.1.0
- Support for EternalJK, and a launcher that opens either engine.
- Desann and Tavion styles for everyone, and combo limits.
- Visible saber holster, with three ways to put the saber away.
## 1.0.4
- Photo mode with camera paths, and camera settings with the game in view.
- New saber blade and trails, an RGB color for each saber, and kyber crystals in the saber menu.
- Ragdoll and full dismemberment.
## 1.0.3
- Swingblock, and a guard that stops kicks and punches and slows you to a walk.
- Bots that fight like duelists, and the Grand Master level.
- HUD in English or Portuguese, and a chat size option.
- Fixed: bots raised their guard late or not at all in some exchanges, and the chat text was tiny.
## 1.0.2
- Fixed: Light and Dark side powers overlapped in the Force screen.
- FPS counter, duel names, chat and console in the new fonts.
## 1.0.1
- New scoreboard.
## 1.0.0
- Timed blocking, Posture, decisive blow, heavy guard, counter, disarm, quick attack, feint, interrupt and clash.
- Unblockable special moves with a cost, and new rules for kicks and the Force.
- Bots and saber NPCs that block with timing.
- New HUD, menus, loading screens and startup screen in two languages, rule presets and the Resolve.exe launcher.

# What comes next
- **1.3:** servers. Private isolated duels and the Arena are in; next, an admin system, more blade styles and emotes.
- **1.4:** single player, starting with the Resolve combat in the campaign.

# Credits and license
- **Bruno "Peregrino" Maciel** (SDG): design, direction and testing.
- [OpenJK](https://github.com/JACoders/OpenJK) and its contributors, and Raven Software for releasing the Jedi Academy source code under the GPLv2. Resolve is released under the same license.
- Fonts under the SIL Open Font License 1.1: Rajdhani (Indian Type Foundry), Inter (The Inter Project Authors) and JetBrains Mono (JetBrains).
- Inspired by Sekiro: Shadows Die Twice (posture), Movie Battles II (swingblock) and the SFX Sabers family of mods (saber look). The holster started from the idea in [Jedi of Freedom's EternalJK](https://github.com/JediofFreedom/JoF_EJK), by lumaya and JoFKypdurron, and so did the isolated duels and the grapple, which JA+ and EternalJK already had.
Gameplay images and clips were edited: framing, slow motion, color and, in the gameplay clip, depth of field. The Profile and in-game menu images are screenshots; the other menu and HUD images were rendered outside the game by the mod's own drawing code.
Star Wars and Jedi Academy are trademarks of their respective owners. Resolve is a non-commercial fan project, not affiliated with or endorsed by Lucasfilm, Disney, Activision or Raven Software.
Bug reports and ideas are welcome in this thread or on [GitHub]({repo}/issues). For bugs, please include the output of `/rs_info` and, if you can, the console with `/rs_debug 1`.
""".replace("{repo}", REPO)


def inline(t, bb):
	if not bb:
		t = html.escape(t, quote=False)
	t = re.sub(r"\[([^\]]+)\]\((https?://[^)]+)\)", r"[url=\2]\1[/url]" if bb else r'<a href="\2">\1</a>', t)
	t = re.sub(r"\*\*(.+?)\*\*", r"[b]\1[/b]" if bb else r"<strong>\1</strong>", t)
	t = re.sub(r"(?<!\*)\*([^*]+)\*(?!\*)", r"[i]\1[/i]" if bb else r"<em>\1</em>", t)
	return re.sub(r"`([^`]+)`", r"[i]\1[/i]" if bb else r"<code>\1</code>", t)


def render(bb):
	out, lst = [], None
	for line in POST.strip().split("\n"):
		kind = line[:1] if line[:2] in ("- ", "+ ") else None
		if lst and kind != lst:
			out.append("[/list]" if bb else ("</ul>" if lst == "-" else "</ol>"))
			lst = None
		if kind and not lst:
			out.append(("[list]" if kind == "-" else "[list=1]") if bb else ("<ul>" if kind == "-" else "<ol>"))
			lst = kind
		if kind:
			out.append(("[*]%s" if bb else "<li>%s</li>") % inline(line[2:], bb))
		elif line.startswith("## "):
			out.append(("\n[size=4][b]%s[/b][/size]" if bb else "<h3>%s</h3>") % inline(line[3:], bb))
		elif line.startswith("# "):
			out.append(("\n[size=6][b]%s[/b][/size]" if bb else "<h2>%s</h2>") % inline(line[2:], bb))
		elif line.startswith("! "):
			assert os.path.isfile(os.path.join(ROOT, "docs", "images", line[2:])), line
			out.append(("[center][img]%s[/img][/center]" if bb else '<p style="text-align:center"><img src="%s" alt="Resolve" style="max-width:100%%"></p>') % (RAW + line[2:]))
		elif line:
			out.append(("%s\n" if bb else "<p>%s</p>") % inline(line, bb))
	if lst:
		out.append("[/list]" if bb else "</ul>")
	return re.sub(r"\n{3,}", "\n\n", "\n".join(out)) + "\n"


bbcode = "Title: Resolve - timed saber combat, Posture and firearms for OpenJK and EternalJK (MP)\n\n" + render(True)
with open(os.path.join(ROOT, "resolve-assets", "docs", "ANUNCIO_JKHUB.txt"), "w", encoding="utf-8", newline="\n") as f:
	f.write(bbcode)
if len(sys.argv) > 1:
	with open(os.path.join(sys.argv[1], "post_jkhub.txt"), "w", encoding="utf-8", newline="\r\n") as f:
		f.write(bbcode)
	with open(os.path.join(sys.argv[1], "post_jkhub.html"), "w", encoding="utf-8") as f:
		f.write('<!DOCTYPE html>\n<html lang="en"><head><meta charset="utf-8"><title>Resolve for JKHub</title>\n<style>body{max-width:860px;margin:24px auto;padding:0 16px;'
				'font:16px/1.55 system-ui,sans-serif}</style></head><body>\n%s</body></html>\n' % render(False))
	# prévia: as mesmas imagens dentro da página, para conferir antes de elas estarem no GitHub (não é para colar)
	with open(os.path.join(sys.argv[1], "post_jkhub.html"), encoding="utf-8") as f:
		page = f.read()
	def embed(m):
		with open(os.path.join(ROOT, "docs", "images", m.group(1)), "rb") as img:
			return 'src="data:image/%s;base64,%s"' % (os.path.splitext(m.group(1))[1][1:].replace("jpg", "jpeg"), base64.b64encode(img.read()).decode())
	with open(os.path.join(sys.argv[1], "post_jkhub_previa.html"), "w", encoding="utf-8") as f:
		f.write(re.sub(r'src="%s([^"]+)"' % re.escape(RAW), embed, page))
print("texto: %d palavras" % len(re.sub(r"\[[^\]]*\]", " ", bbcode).split()))
