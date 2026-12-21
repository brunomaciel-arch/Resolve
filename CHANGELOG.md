# Changelog

All notable changes to Resolve. The detailed history, in Portuguese and covering every development
build, is in [resolve-assets/docs/CHANGELOG.md](resolve-assets/docs/CHANGELOG.md).

1.0.3 is the first public release; 1.0.0 to 1.0.2 were test builds.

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

[1.0.3]: ../../releases/tag/v1.0.3
