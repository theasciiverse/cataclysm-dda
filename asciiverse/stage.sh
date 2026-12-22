#!/bin/sh
# Gathers what ships into stage/, after asciiverse/build.sh: the game, its
# start script, the read-only data upstream's `make install` installs for a
# terminal build (data/core, font, json, mods, names, raw, motd, credits,
# title, plus changelog.txt and fontdata.json), the compiled translations in
# share/locale (where the game looks for them beside --basepath) and the
# licences. No gfx, sound or desktop files. The av archive is stage/ as it
# is; nfpm.yaml installs the same files under /usr.
set -eu
rm -rf stage
mkdir -p stage/data stage/share
if [ -f cataclysm.exe ]; then
  # Windows: the game, the MSYS2 DLLs it needs beside it, and the start
  # program cataclysm-dda.exe (asciiverse/launcher.c, what the script does)
  cp cataclysm.exe stage/
  ldd cataclysm.exe | awk -v p="$MINGW_PREFIX/" 'index($3, p) == 1 { print $3 }' \
    | xargs -r -I{} cp {} stage/
  ${CC:-cc} -O2 -s -municode -o stage/cataclysm-dda.exe asciiverse/launcher.c
else
  cp cataclysm asciiverse/cataclysm-dda stage/
fi
for d in core font json mods names raw motd credits title; do
  cp -R "data/$d" stage/data/
done
cp data/changelog.txt data/fontdata.json stage/data/
cp -R lang/mo stage/share/locale
cp README.md LICENSE.txt LICENSE-OFL-Terminus-Font.txt LICENSE-Apache-Robot-Font.txt stage/
