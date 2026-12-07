# Builds a MusescoreIcon.ttf variant where selected UI glyphs are replaced by Lucide outline icons (ISC license).
# Run: python3 make_icons.py <orig.ttf> <lucide.ttf> <codepoints.json> <out.ttf>
import sys, json, fontforge, psMat
orig, luc, cps, out = sys.argv[1:5]
MAP = {  # MuseScore IconCode -> Lucide icon name
 0xEF1D:'play', 0xF3C9:'pause', 0xEF1E:'square', 0xEF26:'skip-back', 0xEF1F:'repeat',
 0xEF20:'metronome', 0xEF55:'settings', 0xF39C:'chevron-left', 0xF39B:'chevron-right',
 0xEF34:'arrow-right', 0xEF35:'arrow-left', 0xEF98:'keyboard-music', 0xEF4E:'volume-2',
 0xEF19:'undo-2', 0xEF1A:'redo-2', 0xEF18:'zoom-in', 0xEF16:'zoom-out', 0xEF17:'search',
 0xEF2A:'plus', 0xEF13:'ellipsis', 0xEF14:'x', 0xEF63:'pencil', 0xF46B:'layout-dashboard',
 0xF3A5:'file-stack', 0xEF27:'sliders-vertical', 0xF45C:'chart-spline', 0xEF2C:'trash-2',
 0xF3A2:'grip-vertical',
 # v2 (Harris Studio): palettes, Properties and Home
 0xEF11:'chevron-right', 0xEF12:'chevron-down', 0xEF37:'arrow-up', 0xEF36:'arrow-down',
 0xEF5D:'lock-open', 0xEF5C:'lock', 0xEF42:'bold', 0xEF40:'italic', 0xEF41:'underline',
 0xF424:'strikethrough', 0xEF4D:'superscript', 0xEF4C:'subscript', 0xEF3D:'text-align-start',
 0xEF3E:'text-align-center', 0xEF3F:'text-align-end', 0xF4B2:'text-align-justify',
 0xEF3B:'arrow-up-to-line', 0xEF3C:'fold-vertical', 0xEF3A:'arrow-down-to-line', 0xEF29:'save',
 0xEF53:'eye', 0xEF4B:'music', 0xF440:'puzzle', 0xF358:'refresh-cw', 0xEF23:'folder-open',
 0xF3AA:'list', 0xF3A4:'layout-grid', 0xF359:'external-link', 0xF3B6:'globe', 0xF3CE:'triangle-alert',
}
S = 1130.0  # Lucide's 24x24 canvas scaled so the drawn icon (about 20/24 of it) fills MuseScore's 1024 em like the stock glyphs
codes = json.load(open(cps))
T = fontforge.open(orig); L = fontforge.open(luc)
lem = L.em; lcx = lem/2.0; lcy = L.ascent - lem/2.0
done = []
for code, name in MAP.items():
    if name not in codes: print('missing', name); continue
    if code not in T: print('no target', hex(code)); continue
    tg = T[code]; w = tg.width
    bb = tg.boundingBox()
    cx, cy = ((bb[0]+bb[2])/2, (bb[1]+bb[3])/2) if bb[2] > bb[0] else (512, 512)
    cx, cy = 512, 512
    L.selection.select(codes[name]); L.copy()
    T.selection.select(code); T.paste()
    g = T[code]
    s = S/lem
    g.transform(psMat.translate(-lcx, -lcy)); g.transform(psMat.scale(s)); g.transform(psMat.translate(cx, cy))
    g.width = w
    g.removeOverlap(); g.round()
    done.append((hex(code), name))
T.generate(out)
print(len(done), 'glyphs replaced'); print(done)
