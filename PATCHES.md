# Changes from upstream

This is the Asciiverse packaging of Cataclysm: Dark Days Ahead by
CleverRaven and contributors (from Whales' Cataclysm; CC BY-SA 3.0, see
LICENSE.txt), stable release 0.I-1 "Ito-1" (2026-09-20), terminal
(curses) build.

## Import: one commit, not upstream's history

Upstream's git history is about 13 GB (a full clone on 2026-10-17;
122,604 commits lead to 0.I-1), more than GitHub takes in sensible
pushes (2 GB per push) and more than David wants kept anywhere. So
this repository does not carry it, a deliberate exception to the house
rule of an `upstream` remote with history:

- The first commit, "Cataclysm: Dark Days Ahead 0.I-1, unmodified", is
  upstream's 0.I-1 source tree as one commit, credited to "CleverRaven and
  contributors", with the upstream URL, tag and commit
  (`7b2efa5cea38e4d4d97dd0e63b28b9148623da59`) in its message. It is tagged
  `0.I-1`.
- Everything after it is ours, listed below.
- Remote `upstream` (github.com/CleverRaven/Cataclysm-DDA) is set with
  `--no-tags`. Never fetch from it: that pulls the whole history in.

To move to a later stable release: download that release's source
(`https://github.com/CleverRaven/Cataclysm-DDA/archive/refs/tags/<tag>.tar.gz`),
replace the tree with it in a new commit on top of the current import
(same message form, credited the same way, tagged with the upstream tag),
then rebase our commits onto it and update `VERSION=` in
`asciiverse/build.sh`.

## Code

- `src/third-party/flatbuffers/util.h`: musl has no `strtoll_l` or
  `strtoull_l`, so the static Linux build did not compile; on musl the
  plain `strtoll` and `strtoull` are used, which are locale independent
  there (musl's integer parsing ignores the locale). `strtod_l` and
  `strtof_l` stay.
- `src/path_info.cpp`: with `USE_XDG_DIR=1` all of a player's files go to
  `$XDG_DATA_HOME/cataclysm-dda` (default `~/.local/share/cataclysm-dda`):
  saves, memorials, achievements and templates as upstream already did,
  and now also options, keymap and logs, in its `config/` folder (upstream
  put those in `$XDG_CONFIG_HOME/cataclysm-dda`). macOS follows the same
  setting instead of `~/Library/Application Support/Cataclysm`.
- Windows, in the console (since v0.I-1-av.4, x64 and ARM64): upstream's
  non-tiles Windows build draws in a window of its own
  (`src/wincurse.cpp`, GDI). That file is built only under
  `CATA_WINCURSE` now, which is never defined, and so is ImTui's Windows
  block in `src/third-party/imtui/imtui-impl-ncurses.cpp` (key codes for
  wincurse), so Windows takes the ncurses path as Linux does, against
  MSYS2's ncurses, which draws in the console. `src/filesystem.cpp`: a
  Windows-only loop over a path took its parts by non-const reference,
  which libc++ (the ARM64 build's clang) refuses; `const` now. Saves,
  options and memorials go where upstream puts them on Windows,
  `%LOCALAPPDATA%\cataclysm-dda`. Nothing changes on Linux or macOS.
- Windows ARM64, start-up crash (since v0.I-1-av.5): the v0.I-1-av.4
  ARM64 build stopped with an access violation before `main`, even for
  `--version`. `item_controller` (`src/item_factory.cpp`) constructs an
  `Item_factory` whose `init()` fills `Item_factory::iuse_function_list`,
  a `static inline` std::map; clang on Windows runs inline variables'
  initializers after the file's own, so the map was filled before it was
  constructed (libc++'s tree then reads a null begin node; libstdc++, in
  the x64 build, happens to cope). Under `_WIN32` with clang only, the map
  is an ordinary static member defined in `item_factory.cpp` just before
  `item_controller`, so it is constructed first. Checked on windows-11-arm:
  `--version` and the game start.

## Packaging (new files)

- `asciiverse/build.sh`: static Linux build in Alpine (musl, ncursesw,
  zlib), macOS per architecture (`CC_ARCH`) against the system ncurses.
  Upstream's Makefile with `TILES=0 SOUND=0 RELEASE=1 LTO=0 PCH=0
  BACKTRACE=0 LOCALIZE=1 LANGUAGES=all USE_XDG_DIR=1`; tests, astyle and
  the JSON lint off; warnings not errors; the version string fixed to
  `0.I-1`. Builds the `cataclysm` program and the translations only (no
  `zzip` save tool).
- `asciiverse/stage.sh`: gathers what ships: the program, the start
  script, the data upstream's `make install` copies for a terminal build,
  the translations in `share/locale` and the licences.
- `asciiverse/cataclysm-dda`: the start script, which av launches and the
  packages put on PATH. It finds the data beside itself (an av install) or
  in `/usr/share/cataclysm-dda` (the packages, which put the program in
  `/usr/lib/cataclysm-dda`) and passes it with `--basepath`. The game reads
  translations from `<basepath>/share/locale`, hence that folder. The
  game also keeps a cache of its parsed data in `data/cache` when it can
  write there (an av install); it is rebuilt when missing, and a
  read-only data folder (the packages) simply goes without it. av keeps
  files a new release does not ship when it updates, so the script stamps
  the cache with a checksum of the game binary
  (`data/cache/.asciiverse-build`) and drops the cache when the binary has
  changed; otherwise the game would warn about "stale game data" after an
  update. The script follows symlinks to itself, so it also works through
  av's link in `~/.local/bin` (added in v0.I-1-av.2).
- `asciiverse/launcher.c`: the Windows start program, `cataclysm-dda.exe`:
  what the start script does (`--basepath` beside it, the data cache
  dropped when the game is a different build, stamped with the game
  program's size and time), with `TERM` cleared so ncurses draws through
  the console. `asciiverse/build.sh` builds the Windows game in MSYS2
  (UCRT64 with g++, CLANGARM64 with clang++) with the same settings, the
  target named `cataclysm.exe` (upstream prefixes it with the build
  options), `DYNAMIC_LINKING=1` and without upstream's
  `-subsystem,windows`, which would detach the game from the console;
  `asciiverse/stage.sh` copies the MSYS2 DLLs the game needs (ncurses,
  zlib, winpthreads) beside it.
- `asciiverse/nfpm.yaml`: .deb, .rpm, .apk and Arch packages; no desktop
  file. Package versions write 0.I-1 as 0.I.1 (rpm and Arch versions
  cannot hold a dash).
- `asciiverse/record-preview.py`: records the catalog preview.
- `.github/workflows/release.yml`: builds all of it on a tag; both macOS
  architectures on the Intel runner (the arm64 ones were often not
  available), Windows on `windows-2025` and `windows-11-arm`. Upstream's
  own workflows (CleverRaven's CI, release and housekeeping jobs, 35
  files) are removed: they are for CleverRaven's repository and would run
  here on every push.

## Not built

- Tiles, sound and the SDL frontend; the Android, Emscripten, MSVC and
  CMake builds (left in the tree, unused).

- macOS archives in v0.I-1-av.5 are carried over unchanged from
  v0.I-1-av.4: this release changes only code compiled with clang on
  Windows, and GitHub's Mac runners were oversubscribed. The `macos` job is
  off (`if: ${{ false }}`) and `macos-carry` downloads them; remove the
  `if` to build them again.
