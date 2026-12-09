# Harris Studio outline icons

`make_icons.py` (fontforge) copies 58 outline icons from Lucide 1.88.0 (lucide-static npm package, `font/lucide.ttf`
and `font/codepoints.json`, ISC license, see LICENSE-Lucide-ISC.txt) into MuseScore's own icon font at the same
code points, and writes `MusescoreIcon.lucide.ttf`. Copy it to `muse/framework/ui/data/MusescoreIcon.ttf` and rebuild.

    python3 make_icons.py <stock MusescoreIcon.ttf> lucide.ttf codepoints.json MusescoreIcon.lucide.ttf

v1 (28 icons): playback, toolbar and panel icons. v2 (30 more): palettes (expand arrows), Properties (arrows,
locks, bold/italic/underline/strike, super/subscript, text alignment, save, eye) and Home (scores, plugins,
update, open file, list/grid, link, globe, warning). Musical symbols are never replaced.
