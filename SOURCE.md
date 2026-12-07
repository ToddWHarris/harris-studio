# Source code (SOURCE.md)

Harris Studio is free software under the GNU General Public License version 3 (see `LICENSE.txt`,
and `licenses/GPL-3.0.txt` in the download).

It is built on **MuseScore Studio** (https://musescore.org), copyright MuseScore Limited and others,
also GPLv3. All MuseScore copyright notices are kept in the source files.

You are entitled to the complete corresponding source of any Harris Studio program you receive.
The source is the git repository this bundle was built from:

* Branch: `todd-app` (the app), based on `modern-look`, based on MuseScore commit
  `c117dd611e52d502d9d2062df8294fc3ffc933c8` (git ref `upstream`).
* Repository copy: `/workspace/musescore-proto` on the build machine, and the patch series in
  `research/todd-app/patches/` that is included with the bundle.
* MuseScore's own source: https://github.com/musescore/MuseScore

Other open source parts: Qt 6 (LGPLv3, https://www.qt.io), Lucide icons (ISC, see
`licenses/LICENSE-Lucide-ISC.txt`), `libxcb-cursor` / xcb-util-cursor (MIT/X, see `licenses/xcb-util-cursor/`), and the libraries listed in MuseScore's `thirdparty/` and `muse_deps/`.

To build it yourself, follow `UPSTREAM.md` ("Build and tests").
