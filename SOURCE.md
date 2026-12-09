# Source code (SOURCE.md)

Harris Studio is free software under the GNU General Public License version 3 (see `LICENSE.txt`,
and `licenses/GPL-3.0.txt` in the download).

It is built on **MuseScore Studio** (https://musescore.org), copyright MuseScore Limited and others,
also GPLv3. All MuseScore copyright notices are kept in the source files.

You are entitled to the complete corresponding source of any Harris Studio program you receive.
The source is the git repository this bundle was built from:

* Branch `main` (the app). Its first commit is an unchanged snapshot of MuseScore commit
  `c117dd611e52d502d9d2062df8294fc3ffc933c8`, and every later commit is a Harris Studio change, so
  `git log` shows exactly what was changed.
* The `muse/` framework is a git submodule that points at upstream MuseScore. Harris Studio's edits to it are in
  `branding/muse-patches/` and are applied with `buildscripts/harris-studio/apply-muse-patches.sh` (see `UPSTREAM.md`).
* The download bundle also contains the same changes as a patch series in its `patches/` folder.
* MuseScore's own source: https://github.com/musescore/MuseScore

Other open source parts: Qt 6 (LGPLv3, https://www.qt.io), Lucide icons (ISC, see
`licenses/LICENSE-Lucide-ISC.txt`), `libxcb-cursor` / xcb-util-cursor (MIT/X, see `licenses/xcb-util-cursor/`), and the libraries listed in MuseScore's `thirdparty/` and `muse_deps/`.

Not in the source repository, but in the Linux download: the GeneralUser GS SoundFont (download it from
https://schristiancollins.com/generaluser.php, see `branding/soundfonts/THIRD-PARTY-SoundFonts.txt`) and the built
offline handbook (made from the MuseScore Studio Handbook at https://handbook.musescore.org/, CC BY-SA 4.0, with
`branding/handbook/fetch_handbook_source.py` and `build_handbook.py`, see "Offline handbook" in `UPSTREAM.md`).

Harris Studio is supported on Linux only. See `buildscripts/packaging/README.md`.

To build it yourself, follow `UPSTREAM.md` ("Build and tests").
