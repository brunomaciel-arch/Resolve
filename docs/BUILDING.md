# Building Resolve

Resolve builds the three Jedi Academy multiplayer modules from OpenJK's source tree:

| Module | Windows | Linux |
|---|---|---|
| Server game (`codemp/game`) | `jampgamex86_64.dll` | `jampgamex86_64.so` |
| Client game (`codemp/cgame`) | `cgamex86_64.dll` | `cgamex86_64.so` |
| Interface (`codemp/ui`) | `uix86_64.dll` | `uix86_64.so` |

The engine (`openjk.x86_64`) is not built: players use the official OpenJK 64-bit build.

## Requirements

Linux (or WSL) with:

- `cmake` 3.16+, `gcc`/`g++`, `make`
- `mingw-w64` (the `x86_64-w64-mingw32` compilers) for the Windows DLLs and `Resolve.exe`
- `zip`, `git`
- `python3` with `pillow` and `pycairo` (menu, font and test tools)

On Debian or Ubuntu:

```sh
sudo apt install cmake build-essential mingw-w64 zip git python3-pil python3-cairo
```

## One command

```sh
sh resolve-assets/build.sh            # version from codemp/game/rs_public.h
sh resolve-assets/build.sh 1.1.0      # or an explicit version
```

It configures `build-linux/` and `build-win/` (first run only), builds both, runs every test suite,
checks that `docs/CVARS.md` is up to date and writes `dist/RESOLVE-<version>.zip`.

## Step by step

```sh
OPTS="-DCMAKE_BUILD_TYPE=Release \
 -DBuildMPEngine=OFF -DBuildMPDed=OFF -DBuildMPRdVanilla=OFF -DBuildMPRend2=OFF \
 -DBuildSPEngine=OFF -DBuildSPGame=OFF -DBuildSPRdVanilla=OFF \
 -DBuildJK2SPEngine=OFF -DBuildJK2SPGame=OFF -DBuildJK2SPRdVanilla=OFF \
 -DUseInternalJPEG=ON -DUseInternalZlib=ON -DUseInternalPNG=ON"

cmake -S . -B build-linux $OPTS
cmake -S . -B build-win $OPTS \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/Toolchains/x86_64-w64-mingw32.cmake" -DCMAKE_SIZEOF_VOID_P=8
cmake --build build-linux -j
cmake --build build-win -j

sh tests/resolve/run_tests.sh          # all suites; prints TUDO OK when everything passes
sh resolve-assets/package.sh 1.1.0     # dist/RESOLVE-1.1.0.zip
```

`-DCMAKE_SIZEOF_VOID_P=8` is needed with the MinGW toolchain, otherwise the DLLs come out named
`x86`.

## Generated files

Several files in the repository are produced by scripts. Edit the script, run it, and commit both:

| Output | Script |
|---|---|
| `resolve-assets/pk3/ui/rs/*.menu`, `strings.txt` | `resolve-assets/gen_ui.py` |
| `resolve-assets/pk3/ui/jamp/resolve.menu` | `resolve-assets/gen_menu.py` |
| `resolve-assets/pk3/ui/jamp/*controls.menu` | `resolve-assets/gen_controls.py` |
| `resolve-assets/pk3/resolve_*.cfg` (presets) | `resolve-assets/gen_presets.py` |
| `resolve-assets/pk3/fonts/` | `resolve-assets/gen_fonts.py` |
| Menu art, charset, startup screen | `resolve-assets/gen_ui_art.py`, `resolve-assets/art/*.py` |
| `docs/CVARS.md` | `resolve-assets/github/gen_cvar_docs.py` |
| `docs/images/` (menus, HUD, diagram, banner) | `resolve-assets/github/gen_readme_images.py` |
| `docs/images/trailer.gif`, `hero_*.jpg`, `social-preview.png`, `dist/trailer*.mp4` | `resolve-assets/github/make_trailer.py <recording.mp4>` |

## Tests

`tests/resolve/run_tests.sh` compiles and runs, outside the game:

- the cvar list and network limits, the block rules and posture math;
- the movement code frame by frame (guard, swingblock, feint, quick attack, broken posture);
- saber hits against a fake engine (posture, events, disarm, kicks, bots and the duel AI);
- the HUD, the menus (parsed with the game's own keyword tables and drawn by the real menu code),
  the loading screen and the scoreboard.

Preview images of every menu: `sh tests/resolve/ui_previews.sh /tmp/previews`.

## Source package

`package.sh` puts the whole change set as `fonte/resolve.patch` in the release zip, made against the
OpenJK commit in `resolve-assets/OPENJK_BASE`, so the GPL source always travels with the binaries.
