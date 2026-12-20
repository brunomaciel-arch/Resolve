# Contributing to Resolve

Thanks for your interest! Bug reports, balance feedback and pull requests are welcome.

## Reporting bugs

Open an issue with the **Bug report** template. Please include the Resolve version (`/rs_info`),
your OpenJK build, whether it happened online or offline, and, if you can, a demo (`/record name`,
`/stoprecord`) or `/rs_debug 1` console output.

## Ground rules for code

These keep the mod compatible with every OpenJK build and easy to review:

1. **Do not change the engine.** Only `codemp/game`, `codemp/cgame` and `codemp/ui` (and
   `resolve-assets/`, `tests/`, `docs/`). Players run the official OpenJK executable.
2. **Every balance number is a cvar** in `codemp/game/rs_cvars.h` (server rules) or
   `codemp/cgame/rs_cg_cvars.h` (client options), with a description in Portuguese, which is what
   `/rs_info` prints. Run `python3 resolve-assets/github/gen_cvar_docs.py` afterwards.
3. **Mark changes to OpenJK files** with a `// RESOLVE:` comment. New files start with `rs_`,
   `cg_resolve_`, `ui_rs` or `ui_resolve`.
4. **No new compiler warnings** on Linux or Windows (MinGW).
5. **Tests pass:** `sh tests/resolve/run_tests.sh` ends with `TUDO OK`. New rules come with new
   checks.
6. **Menus are generated.** Change `resolve-assets/gen_ui.py` (or the other generators), not the
   `.menu` files, and keep both languages (`tr("KEY", "English", "Português")`).

The fastest way to check everything is `sh resolve-assets/build.sh`.

## Pull requests

Keep each pull request focused on one change, describe what you tested in game and what only the
tests cover, and update `CHANGELOG.md` and `resolve-assets/docs/CHANGELOG.md`.

By contributing you agree that your code is released under the GPLv2, like the rest of the project.
