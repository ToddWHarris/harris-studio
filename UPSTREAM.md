# Staying in step with MuseScore (UPSTREAM.md)

Harris Studio is built on MuseScore Studio, the way Linux Mint is built on Ubuntu.
MuseScore stays the core. Our changes are kept small and in clearly marked places so
a new MuseScore release can be pulled in without pain.

## Where things live

* The first commit of this repository is the exact MuseScore commit this app started from
  (`c117dd611e52d502d9d2062df8294fc3ffc933c8`). Keep a git ref called `upstream` on it when you merge new releases.
* Branch `main` = the Harris Studio app: the modern look (icons, boxed toolbars, colors) and the rebrand on top of upstream.
* `muse/` (the MuseScore framework) is a submodule that points at upstream. Our edits there are kept in this
  repository as `branding/muse-patches/0001-harris-studio-muse-framework.patch` and are applied (together with the
  icon font copy) by `buildscripts/harris-studio/apply-muse-patches.sh`. Run it after
  `git submodule update --init` and again after every merge that moves the `muse` submodule.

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
3. Merge (simplest, keeps history): `git checkout main && git merge upstream`.
   Or rebase (cleaner history): `git rebase --onto upstream upstream-old main`.
4. Resolve conflicts. Expect them mostly in `version.cmake`, `SetupConfigure.cmake`,
   `src/app/main.cpp`, and the QML files from modern-look. Our edits are small, keep both sides.
5. Update the `muse` submodule to the revision the new MuseScore expects, then re-run
   `buildscripts/harris-studio/apply-muse-patches.sh` (see above) and fix any hunk that no longer applies.
6. Re-run the generator if the icon sizes changed: `python3 branding/make_brand_assets.py`.
7. Configure and build (see below), then re-run the tests.

## Build and tests

    buildscripts/harris-studio/apply-muse-patches.sh   # once, after git submodule update --init
    cmake -B build -G Ninja -DMUSE_MODULE_UPDATE=OFF -DMUSE_MODULE_CLOUD=OFF \
          -DMUSE_MODULE_LEARN=OFF -DMUSE_MODULE_LANGUAGES=OFF -DMUSE_MODULE_MEDIA=OFF
    cmake --build build -j3
    ctest --test-dir build --output-on-failure      # unit tests (MUSE_BUILD_UNIT_TESTS=ON)

For a release build (what users get) add `-DMUSE_APP_BUILD_MODE=release`. Then the titles have no
"Development", the Diagnostics menu and the DevTools tab are hidden, and settings and data go to
`HarrisStudio5` folders instead of `HarrisStudio5Development`. The default build mode is `dev`.
On its first start, a release build copies the settings file (`~/.config/HarrisStudio/HarrisStudio5Development.conf`),
the app data folder (`~/.local/share/HarrisStudio/HarrisStudio5Development`) and the user files folder
(`~/Documents/HarrisStudio5Development`) from the development build into the `HarrisStudio5` ones. If there is no
development folder, it uses the older Harris Score folders. Existing `HarrisStudio5` files are never overwritten and
the old folders are kept (`harrisMigrateDevFoldersToRelease` in `src/app/main.cpp`).
The About box shows the short git commit as the revision, found at configure time (`CMakeLists.txt`); if git is
missing it shows "Unknown". "Check for updates..." is not in the Help menu, and in release builds the Diagnostics
submenu is not in Help either.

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

## The muse/ patch (all framework edits)
All of our edits inside `muse/` are in `branding/muse-patches/0001-harris-studio-muse-framework.patch`
(see `branding/muse-patches/README.md`). Apply it with `buildscripts/harris-studio/apply-muse-patches.sh`
before you configure the build. It covers the offline behaviour (network always offline,
`framework/network/internal/networkconfiguration.cpp`), the remote-control switch below
(`framework/rcontrol`), the SoundFont fallback below, the audio and MIDI client names, and the modern look QML.

## Plugins, command line and remote control (Dec 10, 2026)
All three come from MuseScore and stay on in the release build; the handbook chapter
`branding/handbook/chapters/16-plugins-command-line-remote-control.md` explains them for users.
* Plugins: Extensions menu and the Home > Plugins page, no online store. The bundle ships the example
  `branding/plugins/count-notes.qml` in `share/mscore-5.0/plugins/count-notes/`.
* Command line: `-o`, `-j` and the other converter options. `-platform <name>` (for example `offscreen`) is now
  left to Qt instead of being read as a score file (`src/app/internal/commandlineparser.cpp`, `src/app/main.cpp`).
* Remote control: the MCP server (`muse/framework/rcontrol`, streamable HTTP on `http://127.0.0.1:2212/mcp`,
  localhost only, Origin checked) follows Preferences > General > "Allow AI assistants and scripts to control
  Harris Studio (this computer only)", settings key `rcontrol/remoteControlEnabled`, off by default. It starts and
  stops live. `HARRIS_STUDIO_REMOTE_CONTROL=1` forces it on and `=0` forces it off for one session. Every
  rcommand command with MCP availability becomes a tool (317 with the example plugin enabled), and enabled
  plugins appear as `extension.plugin.v1.<path>.main` tools.
* Remote control, reading a score: `notation.read-score-summary`, `notation.read-measures` and
  `notation.read-selection` (`src/notation/notationcommands.h`, handlers in `notationactioncontroller.cpp`, the
  reader in `src/notation/internal/scorereader.cpp`, tests in `src/notation/tests/scorereader_tests.cpp`). They only
  read the score (no undo step, no change to the unsaved state). Measures are counted from 1 including a pickup;
  pitches are concert pitch with the written pitch added on transposing staves; answers page by whole measures.
  `project.open` no longer needs `display_name`. Tools for online services are hidden (see the muse/ patch).
  Known limits: tools that open a dialog (for example `notation.open-staff-properties`) wait for a person;
  with a second score window open, the server stays with the first window.

## SoundFont playback fallback (part of the muse/ patch)
The muse/ patch edits
`muse/framework/audio/engine/internal/synthesizers/fluidsynth/fluidresolver.cpp`. MuseScore's default
"MS Basic" SoundFont is not shipped, so when it is missing the app plays with another installed SoundFont:
`$HARRIS_STUDIO_DEFAULT_SOUNDFONT` if set, else GeneralUser GS, FluidR3, Timbres of Heaven, else the first one found.

## Offline handbook
`branding/handbook/build_handbook.py <musescore-handbook-dir> <image-cache> <out>` builds the offline
handbook (adapted MuseScore Studio Handbook, CC BY-SA 4.0, plus Harris Studio chapters in `branding/handbook/chapters`).

The MuseScore handbook source is not in this repository. The MuseScore Studio Handbook is published with GitBook at
https://handbook.musescore.org/ (CC BY-SA 4.0, MuseScore Limited and contributors). GitBook serves the page index at
https://handbook.musescore.org/llms.txt and the Markdown of every page at the page URL plus `.md`. Download it with:

```
python3 branding/handbook/fetch_handbook_source.py <musescore-handbook-dir> <image-cache>
pip install markdown
python3 branding/handbook/build_handbook.py <musescore-handbook-dir> <image-cache> <out>
```

`fetch_handbook_source.py` saves `llms.txt` and the English (US) pages under their URL paths (for example
`basics/entering-notes-and-rests.md`) and each image under `sha1(url)[:16]` in the image cache, which is the layout
`build_handbook.py` reads. Images that fail to download are left out of the built handbook.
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
`apply-muse-patches.sh` copies it into place. After updating the `muse` submodule, run the script again (or re-run the generator on the new stock font) and rebuild.

## Rename to Harris Studio (Dec 7, 2026)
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
The ALSA/JACK/PipeWire client names and the shortcuts file filter are part of the muse/ patch.

## Speedy Entry placeholder rests (Dec 7, 2026)
`src/engraving/editing/speedyfiller.h` and `NotationPainting::paintView`: while Speedy Entry is on, the automatic
rests after the input position in the measure being entered are drawn transparent on screen (never in print/PDF).
Tests: `Engraving_SpeedyEntryTests.OnePress_*` and `FillerRange_InactiveAtMeasureStart`.

## Duration picks do not change a leftover selection (Dec 7, 2026)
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
