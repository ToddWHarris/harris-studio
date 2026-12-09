Bundled Linux libraries for the Harris Studio portable tarball
=============================================================

libxcb-cursor.so.0 (xcb-util-cursor)
  Why: Qt 6.5 and later need this library to load the xcb platform plugin.
  Linux Mint 22 / Ubuntu 24.04 often do not have the libxcb-cursor0 package
  installed, and Harris Studio would then fail to open a window.

  Source: Ubuntu 24.04 LTS (noble) package libxcb-cursor0 0.1.4-1build1 amd64
  http://archive.ubuntu.com/ubuntu/pool/universe/x/xcb-util-cursor/libxcb-cursor0_0.1.4-1build1_amd64.deb
  Upstream: https://xcb.freedesktop.org
  License: MIT/X (see xcb-util-cursor/copyright)
  glibc: the package depends on libc6 >= 2.38; Mint 22.3 has 2.39.

  The launcher already puts <prefix>/lib on LD_LIBRARY_PATH. After
  cmake --install (or when assembling the tarball tree), run:

    branding/linux-libs/bundle-linux-libs.sh /path/to/harris-studio

  That copies the library into <prefix>/lib and the copyright into
  <prefix>/licenses/xcb-util-cursor/.
