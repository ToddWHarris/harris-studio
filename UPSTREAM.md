# Staying in step with MuseScore (UPSTREAM.md)

Harris Studio is built on MuseScore Studio, the way Linux Mint is built on Ubuntu.
MuseScore stays the core. Our changes are kept small and in clearly marked places so
a new MuseScore release can be pulled in without pain.

## Where things live

* Git ref `upstream` = the exact MuseScore commit this app started from
  (`c117dd611e52d502d9d2062df8294fc3ffc933c8`). Never commit to it.
* Branch `modern-look` = the modern look (icons, boxed toolbars, colors) on top of upstream.
* Branch `todd-app` = the Harris Studio rebrand on top of `modern-look`.
* `muse/` (the MuseScore framework) is a submodule. Our edits there are kept as patch files in
  `research/todd-app/patches/` (`muse-framework-*.patch`) and must be re-applied after a merge:
  `cd muse && git apply ../research/todd-app/patches/muse-framework-*.patch`.

## What we changed (so you know where conflicts can come from)

* `branding.cmake` (new). The one place for the name, slug, org and credit line.
* `version.cmake`, `SetupConfigure.cmake`, `src/app/app_config.h.in`, `src/app/main.cpp`,
  `src/app/CMakeLists.txt`, `src/app/app.qrc`: small edits to read the brand values.
* `src/appshell/...` About dialog, window title, splash text, first-launch defaults.
* `share/icons/...`, `branding/make_brand_assets.py`: original generated icon and splash.
* Online modules (update, cloud, learn, languages, media) switched off in `SetupConfigure.cmake`.
* modern-look changes: QML styling, Lucide icon font, boxed toolbar groups.

## How to take a new MuseScore release

1. Fetch the new MuseScore source into a remote called `musescore`:
   `git remote add musescore https://github.com/musescore/MuseScore.git` (once), then
   `git fetch musescore --tags`.
2. Move the marker: `git branch -f upstream <new-release-tag-or-commit>`.
   (Keep the old one as `upstream-old` until the merge is done.)
3. Merge (simplest, keeps history): `git checkout todd-app && git merge upstream`.
   Or rebase (cleaner history): `git rebase --onto upstream upstream-old todd-app`.
4. Resolve conflicts. Expect them mostly in `version.cmake`, `SetupConfigure.cmake`,
   `src/app/main.cpp`, and the QML files from modern-look. Our edits are small, keep both sides.
5. Re-apply the `muse/` patches (see above) and update the `muse` submodule to the revision
   the new MuseScore expects.
6. Re-run the generator if the icon sizes changed: `python3 branding/make_brand_assets.py`.
7. Configure and build (see below), then re-run the tests.

## Build and tests

    ./configure.sh        # or: cmake -B build -G Ninja -DMUSE_MODULE_UPDATE=OFF \
                          #   -DMUSE_MODULE_CLOUD=OFF -DMUSE_MODULE_LEARN=OFF \
                          #   -DMUSE_MODULE_LANGUAGES=OFF -DMUSE_MODULE_MEDIA=OFF ...
    cmake --build build -j3
    ctest --test-dir build --output-on-failure      # unit tests (MUSE_BUILD_UNIT_TESTS=ON)

Note: on a brand-new build folder run `cmake .` twice (or pass the `-D` flags above) so the
online modules are really off. Then check `muse_framework_config.h` shows
`/* #undef MUSE_MODULE_CLOUD */` and the same for LEARN, UPDATE, LANGUAGES, MEDIA.

After the tests pass, do the smoke test: start the app with a throwaway `HOME`, confirm the
settings go to `~/.config/HarrisStudio/` (not `~/.config/MuseScore/`), the window title and About
box read "Harris Studio", and the first run makes no network calls
(`unshare -rn ./harris-studio` should start and behave the same).

## Licence duties when merging

Keep every MuseScore copyright notice. Keep `LICENSE.txt` (GPLv3). Keep the About line
"Built on MuseScore (musescore.org), GPLv3". Do not use the MuseScore name or logo as the brand.

## Extra muse/ patch for the offline behaviour
`patches/muse-framework-harris-studio-offline.patch` (network always offline, remote-control port off) edits
`muse/framework/network/internal/networkconfiguration.cpp` and `muse/framework/rcontrol/rcontrolmodule.cpp`.
Re-apply it after updating the `muse` submodule.

## Extra muse/ patch for SoundFont playback
`patches/muse-framework-harris-studio-soundfont-fallback.patch` edits
`muse/framework/audio/engine/internal/synthesizers/fluidsynth/fluidresolver.cpp`. MuseScore's default
"MS Basic" SoundFont is not shipped, so when it is missing the app plays with another installed SoundFont:
`$HARRIS_STUDIO_DEFAULT_SOUNDFONT` if set, else GeneralUser GS, FluidR3, Timbres of Heaven, else the first one found.
Re-apply it after updating the `muse` submodule.

## Offline handbook
`branding/handbook/build_handbook.py <musescore-handbook-checkout> <image-cache> <out>` builds the offline
handbook (adapted MuseScore Studio Handbook, CC BY-SA 4.0, plus Harris Studio chapters in `branding/handbook/chapters`).
Copy `<out>` to `share/mscore-5.0/handbook` in the app folder. Rebuild it after a merge so the shortcut list
and version page match.

## Bundled libxcb-cursor for the Linux tarball
Qt 6.5 and later need `libxcb-cursor.so.0` to load the xcb platform plugin. Linux Mint 22
and Ubuntu 24.04 often do not have the `libxcb-cursor0` package installed. After assembling
the portable tree, run `branding/linux-libs/bundle-linux-libs.sh <prefix>`. That copies the
Ubuntu 24.04 (noble) `libxcb-cursor0` 0.1.4-1build1 library into `<prefix>/lib` (already on
the launcher `LD_LIBRARY_PATH`) and the MIT/X copyright into `licenses/xcb-util-cursor/`.

## Outline icons (Lucide 1.88.0, ISC)
The icon font `muse/framework/ui/data/MusescoreIcon.ttf` is replaced by `branding/icons/MusescoreIcon.lucide.ttf`
(58 Lucide glyphs at MuseScore's own code points, built by `branding/icons/make_icons.py`; see branding/icons/README.md).
After updating the `muse` submodule, copy it over again (or re-run the script on the new stock font) and rebuild.

## Rename to Harris Studio (LF-16, Dec 7, 2026)
The app was called "Harris Score" until Dec 7, 2026. Everything user-facing now reads "Harris Studio":
`branding.cmake` (name, slug `harris-studio`, id/org `HarrisStudio`, desktop id `org.harrisstudio.HarrisStudio`,
own version `APP_BRAND_VERSION`), env vars `HARRIS_STUDIO_ALLOW_NETWORK`, `HARRIS_STUDIO_REMOTE_CONTROL`,
`HARRIS_STUDIO_HANDBOOK_DIR`, `HARRIS_STUDIO_DEFAULT_SOUNDFONT`, desktop file `branding/harris-studio.desktop.in`.
`src/app/main.cpp` copies the old folders once (`~/.config/HarrisScore`, `~/.local/share/HarrisScore`,
`~/Documents/HarrisScore5Development`) to the new names when the new ones do not exist yet; the old ones are kept.
`HS_BRAND_VERSION` / `HS_BASE_VERSION` (SetupConfigure.cmake) feed the About box and File > Project properties,
which shows "Harris Studio version: <APP_BRAND_VERSION>" for files saved by Harris Studio (they carry the MuseScore
base version `MUSE_APP_VERSION` for file compatibility).
Kept on purpose: file format names (MuseScore file .mscz, style .mss, palette .mpal, drumset .drm, chord symbol
style), the internal `share/mscore-5.0` folder, MusicXML `<software>` tag, MuseScore font names (MuseScore Tab ...),
messages about files from other MuseScore versions, the GPL credit and "built on MuseScore" lines.
Extra muse/ patch: `patches/muse-framework-harris-studio-lf16.patch` (ALSA/JACK/PipeWire client names, shortcuts
file filter). The offline and SoundFont muse patches are now named `muse-framework-harris-studio-*.patch`.

## Speedy Entry placeholder rests (LF-15, Dec 7, 2026)
`src/engraving/editing/speedyfiller.h` and `NotationPainting::paintView`: while Speedy Entry is on, the automatic
rests after the input position in the measure being entered are drawn transparent on screen (never in print/PDF).
Tests: `Engraving_SpeedyEntryTests.OnePress_*` and `FillerRange_InactiveAtMeasureStart`.

## Duration picks do not change a leftover selection (LF-17, Dec 7, 2026)
`NotationNoteInput` remembers when the selection was left behind by note input (`selectionLeftByNoteInput()`, new in
`INotationNoteInput`). While that is true, or while in note input mode, picking a duration, the rest button or the dot
(toolbar, palette or keys) only arms the value: `setDuration`, `toggleRest` and `toggleDots` set the input state
and keep the armed duration/rest, which `startNoteInput` applies to the next note. The flag clears as soon as the
selection changes, so after a deliberate click on a note the stock select-then-change behaviour is unchanged.
`NotationActionController::toggleDots` no longer changes the selection in note input mode, whatever the preference
"add accidentals, dots and articulations to the next note entered" says. `NotationNoteInput::announce` also skips
the screen reader call when no accessibility controller is registered (unit tests).
Tests: `Notation_NotationInteractionTests.DurationPick_*`.

## Linux bundle
`branding/linux-bundle/make-bundle.sh <previous-tree> <build-dir> <handbook-out> <patches-dir> <out-dir>` assembles
`harris-studio-linux-x86_64.tar.gz` (+ .sha256). Qt runtime, libs and licences come from the previous tree.
