# Harris Studio

Music notation software for writing, arranging and printing scores. Harris Studio is built on the open source
MuseScore Studio code. It adds Finale-style fast note entry, a calmer modern look, a fully offline design and some
extra tools for choir, band and piano music.

> **Built on MuseScore. Not affiliated with or endorsed by MuseScore or Muse Group.**
> Harris Studio is an independent project. It is not made, supported or endorsed by MuseScore Limited or Muse Group.
> "MuseScore" is a trademark of MuseScore Limited and is used here only to say what this software is built on.
> Harris Studio has its own name and app icon, and it does not connect to MuseScore.com.

![A full orchestral score in page view](docs/screenshots/page-view.png)

More pictures: [Speedy Entry](docs/screenshots/speedy-entry.png), [Studio view](docs/screenshots/studio-view.png),
[playback with the mixer](docs/screenshots/playback.png), the [Home page](docs/screenshots/home.png) and the
[About box](docs/screenshots/about-box.png).

## What it can do

Harris Studio keeps everything MuseScore Studio does for engraving, playback, MusicXML and MIDI, and adds:

- **Speedy Entry.** Enter notes from a MIDI keyboard the way Finale users expect. Hold keys, press a duration key to
  enter the chord, add ties, grace notes and accidentals. (prototype)
- **Finale import.** Opens Finale `.musx` files. This is the work of the MuseScore community (upstream pull request
  #31594 by rpatters1 and contributors), ported to the current code. (prototype)
- **Print score and parts in one job**, with copies per part, 2-up pages and duplex padding. (prototype)
- **Finale-style transport** and click and count-off settings. (prototype)
- **Palette keys.** Give any palette cell its own key command. (prototype)
- **Bookmarks** saved inside the score (View > Bookmarks). (prototype)
- **Export parts.** Save one part, or all parts, as their own score files. (prototype)
- **Studio view** (View > Studio view), several **page view styles**, **Clone lyrics** to other staves and **Add again**.
- **A modern look.** Boxed toolbars, a soft page shadow and Lucide outline icons (ISC license).
- **Works offline.** No account, no cloud saving, no update check, no online scores. Network access is blocked unless
  you start the app with `HARRIS_STUDIO_ALLOW_NETWORK=1`.
- **Offline handbook.** Press F1. It is adapted from the MuseScore Studio Handbook (CC BY-SA 4.0) and has extra
  chapters for the Harris Studio features.
- **Sounds.** GeneralUser GS is the default SoundFont. MuseScore General is included too, and you can add your own
  SoundFonts.

Harris Studio is a 1.0.0 early release. Items marked "prototype" work and have tests, but they
have had less real-world use than the rest.

## Install

Release downloads are not published yet.

When they are, on Linux x86_64 (tested on Linux Mint 22) you unpack `harris-studio-linux-x86_64.tar.gz` and run
`harris-studio`. The `libxcb-cursor` library that Qt needs is included.

**Linux only.** Windows, macOS, AppImage and Flatpak packages are not supported. Their packaging files from
MuseScore are still in `buildscripts/packaging/` so upstream merges stay simple, but they are not built or tested.
See [buildscripts/packaging/README.md](buildscripts/packaging/README.md).

## Build from source

You need Qt 6, CMake 3.28 or newer, Ninja and a C++20 compiler.

1. Clone with the submodules: `git clone --recurse-submodules https://github.com/ToddWHarris/harris-studio.git`
2. The `muse/` framework submodule points at upstream MuseScore, and Harris Studio has a few changes to it.
   Apply them once: `buildscripts/harris-studio/apply-muse-patches.sh`
3. Configure and build as described in [UPSTREAM.md](UPSTREAM.md) ("Build and tests"). For a release build, pass
   `-DMUSE_APP_BUILD_MODE=release`.
4. Optional: the GeneralUser GS SoundFont and the offline handbook are not in the source repository. See
   `branding/soundfonts/README-SoundFonts.txt` and "Offline handbook" in [UPSTREAM.md](UPSTREAM.md).

The app name and branding live in one file, `branding.cmake`.

## License

Harris Studio is free software under the **GNU General Public License version 3**. See [LICENSE.txt](LICENSE.txt).

It contains code from MuseScore Studio, copyright MuseScore Limited and others, also licensed under GPLv3. All of
their copyright notices are kept. Harris Studio changes are copyright 2026 Todd W Harris. You are entitled to the
full source of any Harris Studio program you receive, see [SOURCE.md](SOURCE.md).

Other parts keep their own licenses: Qt (LGPLv3), Lucide icons (ISC), the handbook text adapted from MuseScore
(CC BY-SA 4.0) and the SoundFonts (see `branding/soundfonts/THIRD-PARTY-SoundFonts.txt`). Muse Sounds is not included.

## Built with Grok

Harris Studio was built by Todd W Harris together with a team of AI agents running on Grok Bot. Todd decides what ships.

## Credits

Thanks to the MuseScore project and its contributors, to rpatters1 and contributors for the Finale import, and to
S. Christian Collins for GeneralUser GS and MuseScore General.
