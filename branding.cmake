# SPDX-License-Identifier: GPL-3.0-only
#
# Harris Studio: ONE PLACE TO CHANGE THE APP NAME AND BRANDING.
# Harris Studio is a derivative work of MuseScore Studio (GPLv3), see UPSTREAM.md and SOURCE.md.
# To rename the app, edit the values below (the name is a one-line change: APP_BRAND_NAME and APP_BRAND_SLUG)
# and rebuild. Everything else (window title, About box, executable name, settings and data folders,
# desktop file, bundle names) is derived from these values.

set(APP_BRAND_NAME "Harris Studio")                 # shown to the user: window title, About box, menus
set(APP_BRAND_SLUG "harris-studio")                 # executable name, desktop file, bundle folder
set(APP_BRAND_ID   "HarrisStudio")                  # no spaces: settings/data/cache folder names (QCoreApplication name)
set(APP_BRAND_ORG  "HarrisStudio")                  # QCoreApplication organization: parent settings folder
set(APP_BRAND_ORG_DOMAIN "harris-studio.invalid")   # placeholder domain (only used by macOS/Windows integration)
set(APP_BRAND_DESKTOP_ID "org.harrisstudio.HarrisStudio")
set(APP_BRAND_VERSION "1.0.0")                     # Harris Studio's own version (About box, Project properties)
set(APP_BRAND_TAGLINE "Music notation, built on MuseScore")

# Credit shown in the About box (keep this line: it is the GPL credit to the upstream project)
set(APP_BRAND_CREDIT "Built on MuseScore (musescore.org), GPLv3")

# No MuseScore.com / update / news / language-download / learn modules: nothing online from MuseScore.
set(HS_DISABLE_ONLINE_MODULES ON)
