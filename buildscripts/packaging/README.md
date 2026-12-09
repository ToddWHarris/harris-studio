# Packaging (Harris Studio)

Harris Studio is released for **Linux x86_64 only**. The supported package is the portable tarball
`harris-studio-linux-x86_64.tar.gz`, assembled by `branding/linux-bundle/make-bundle.sh` (see `UPSTREAM.md`,
"Linux bundle"). The Linux desktop entry, AppStream metadata, MIME type and man page templates in `Linux+BSD/` are
used by the normal CMake install on Linux.

The other packaging configurations come from MuseScore Studio and are kept so that merges from upstream stay
simple. Harris Studio does not build, test or support them:

| Folder or file | What it is | Status |
| --- | --- | --- |
| `Windows/` | WiX installer and PortableApps package | Unsupported. Not built or tested. |
| `macOS/` | App bundle, signing entitlements and disk image | Unsupported. Not built or tested. |
| `Linux+BSD/SetupAppImagePackaging.cmake`, `buildscripts/ci/linux/tools/make_appimage.sh` | AppImage | Unsupported. Use the tarball. |
| Flatpak | MuseScore's Flatpak is maintained outside this repository (Flathub) | Not available for Harris Studio. |

Some of these files still carry MuseScore names (for example `org.musescore.MuseScore.desktop.in`). The `.in` templates
that the Linux build uses are filled in by CMake at configure time.
