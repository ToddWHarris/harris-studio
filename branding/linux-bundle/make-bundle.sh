#!/usr/bin/env bash
# Harris Studio: assemble the portable Linux tarball tree.
# Usage: make-bundle.sh <previous-bundle-tree> <build-dir> <handbook-out-dir> <research-patches-dir> <out-dir>
# The Qt runtime (qt/), the bundled libraries (lib/) and their licences (licenses/) are taken from the previous
# bundle tree (they do not change between app versions); the app binary, handbook, launcher, desktop file,
# icon, notes and patches are new. Prints the path of the .tar.gz at the end.
set -euo pipefail
PREV="${1:?previous bundle tree}"; B="${2:?build dir}"; HB="${3:?handbook out}"; PATCHES="${4:?patches dir}"; OUT="${5:?out dir}"
SRC="$(cd "$(dirname "$0")/../.." && pwd)"
var() { sed -n "s/^set($1 *\"\([^\"]*\)\".*/\1/p" "$SRC/branding.cmake" | head -1; }
NAME="$(var APP_BRAND_NAME)"; SLUG="$(var APP_BRAND_SLUG)"; ID="$(var APP_BRAND_ID)"; HSVER="$(var APP_BRAND_VERSION)"
T="$OUT/$SLUG-linux-x86_64/$SLUG"
rm -rf "$OUT/$SLUG-linux-x86_64"; mkdir -p "$T/bin" "$T/docs" "$T/patches"
cp -a "$PREV/qt" "$PREV/lib" "$PREV/licenses" "$PREV/LICENSE.txt" "$T/"
mkdir -p "$T/share/mscore-5.0/sound"
cp -a "$PREV/share/mscore-5.0/sound/GeneralUser-GS.sf2" "$PREV/share/mscore-5.0/sound/GeneralUser-GS-LICENSE.txt" "$T/share/mscore-5.0/sound/"
cp "$SRC/branding/soundfonts/README-SoundFonts.txt" "$T/share/mscore-5.0/sound/"
cp "$SRC/branding/soundfonts/MuseScore_General.sf3" "$SRC/branding/soundfonts/MuseScore_General-LICENSE.md" "$T/share/mscore-5.0/sound/"
cp "$SRC/branding/soundfonts/THIRD-PARTY-SoundFonts.txt" "$T/licenses/"
cp -a "$HB" "$T/share/mscore-5.0/handbook"
mkdir -p "$T/share/mscore-5.0/plugins/count-notes"
cp "$SRC/branding/plugins/count-notes.qml" "$T/share/mscore-5.0/plugins/count-notes/"
ln -s share/mscore-5.0/handbook "$T/Handbook"
ln -s share/mscore-5.0/sound "$T/SoundFonts"
install -m 755 "$B/src/app/$SLUG" "$T/bin/$SLUG"; strip "$T/bin/$SLUG"
cat > "$T/$SLUG" <<LAUNCH
#!/bin/bash
# $NAME launcher. Settings go to ~/.config/$ID and ~/.local/share/$ID (copied once from the old
# Harris Score folders if they exist), never to MuseScore's folders. Remote servers are blocked by default.
HERE="\$(cd "\$(dirname "\$(readlink -f "\${BASH_SOURCE[0]}")")" && pwd)"
export LD_LIBRARY_PATH="\$HERE/qt/lib:\$HERE/lib\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="\$HERE/qt/plugins"
export QML_IMPORT_PATH="\$HERE/qt/qml"
export QML2_IMPORT_PATH="\$HERE/qt/qml"
export QT_QPA_PLATFORM_PLUGIN_PATH="\$HERE/qt/plugins/platforms"
exec "\$HERE/bin/$SLUG" "\$@"
LAUNCH
chmod 755 "$T/$SLUG"
grep -v '^#' "$SRC/branding/$SLUG.desktop.in" > "$T/$SLUG.desktop"
cp "$SRC/share/icons/AppIcon/HS_AppIcon_256x256.png" "$T/$SLUG.png"
cp "$SRC/SOURCE.md" "$SRC/UPSTREAM.md" "$T/"
cp "$PREV"/docs/* "$T/docs/" 2>/dev/null || true
cp "$PATCHES"/*.patch "$T/patches/"
"$SRC/branding/linux-libs/bundle-linux-libs.sh" "$T" >/dev/null
cat > "$T/README-START-HERE.txt" <<README
$NAME $HSVER (prototype)
$(printf '%*s' $(( ${#NAME} + ${#HSVER} + 13 )) '' | tr ' ' '=')
Music notation software built on MuseScore Studio (musescore.org), GPLv3. It used to be called Harris Score.
It is its own app: own name, icon, settings and data folders. It is not made or endorsed by MuseScore Limited.

Run it:    ./$SLUG              (or ./$SLUG some-score.mscz)
Settings:  ~/.config/$ID/   data: ~/.local/share/$ID/   documents: ~/Documents/${ID}5/
           On the first start, settings from the old Harris Score folders are copied over (the old folders stay).
           MuseScore's own folders are never read or written.
Opens:     .mscz .mscx MusicXML (.musicxml .mxl .xml) MIDI.
Offline:   no update checker, no MuseScore.com sign-in/upload/score manager, no news, no Muse Sounds downloads,
           no telemetry, and no open network port. Developers can allow network with HARRIS_STUDIO_ALLOW_NETWORK=1.
Plugins:   Extensions > Manage extensions. Put .qml plugins in ~/Documents/${ID}5/Plugins. The example
           "Count notes" plugin is included. No online plugin store.
Commands:  ./$SLUG -platform offscreen -o song.pdf song.mscz   (also .musicxml .mp3 .wav .png .mid ...)
           ./$SLUG -platform offscreen -j jobs.json            (batch job, see the handbook)
Remote:    Preferences > General > "Allow AI assistants and scripts to control $NAME (this computer only)"
           starts an MCP server at http://127.0.0.1:2212/mcp (off by default, this computer only).
           HARRIS_STUDIO_REMOTE_CONTROL=1 forces it on for one session, =0 forces it off.
Handbook:  Help > Handbook (F1) opens the offline handbook (folder Handbook/). Adapted from the MuseScore Studio
           Handbook (CC BY-SA 4.0); see Handbook/license.html.
Sound:     GeneralUser GS is bundled in SoundFonts/ and is the default. MuseScore General is bundled too.
           Timbres of Heaven is not bundled (its author does not allow redistribution); see
           SoundFonts/README-SoundFonts.txt to add it for your own use. Mixer > Sound > Get more sounds lists
           free SoundFonts and can add a SoundFont file from your computer.
           Muse Sounds are not available (they need MuseHub, an online account and the official MuseScore app).
Saving:    scores are saved on this computer only (no cloud).
Speedy:    in Speedy Entry, each duration key enters one note or rest.
Entry:     in any note input mode, the filler rests after the input position are hidden on screen in the measure
           you are entering. They show once the cursor moves to a later measure, or when note input ends.

Rename it: edit branding.cmake in the source (one file) and rebuild. See UPSTREAM.md and SOURCE.md.
Licence:   LICENSE.txt (GPLv3 plus MuseScore's font exception), licenses/ (GPL-3.0.txt and the libraries).
Source:    SOURCE.md and patches/ (git format-patch series on top of MuseScore c117dd6, plus muse/ patches).
README
cd "$OUT/$SLUG-linux-x86_64"
tar -czf "$OUT/$SLUG-linux-x86_64.tar.gz" "$SLUG"
( cd "$OUT" && sha256sum "$SLUG-linux-x86_64.tar.gz" > "$SLUG-linux-x86_64.tar.gz.sha256" )
echo "$OUT/$SLUG-linux-x86_64.tar.gz"
