#!/usr/bin/env python3
"""Generates Harris Studio's ORIGINAL placeholder logo, app icons and splash background (no MuseScore or Finale artwork).
Mark: a stylised fermata (arc over a dot) in amber on deep navy. Run from the repo root: python3 branding/make_brand_assets.py
Needs Pillow. Outputs: share/icons/AppIcon/HS_AppIcon_<N>x<N>.png, src/appshell/qml/MuseScore/AppShell/resources/app_logo.svg,
src/appshell/resources/LoadingScreen.svg"""
import os
from PIL import Image, ImageDraw
BG = (14, 26, 51); ACCENT = (245, 165, 36); LINE = (120, 140, 180)
def mark_svg(w, h, cx, cy, s, stroke):
    # fermata arc centred at cx,cy; s = half width
    return (f'<path d="M {cx-s} {cy} A {s} {s*0.95} 0 0 1 {cx+s} {cy}" fill="none" stroke="#F5A524" stroke-width="{stroke}" stroke-linecap="round"/>'
            f'<circle cx="{cx}" cy="{cy-s*0.28}" r="{stroke*0.85}" fill="#F5A524"/>')
def icon(n):
    k = 4; N = n*k
    im = Image.new('RGBA', (N, N), (0,0,0,0)); d = ImageDraw.Draw(im)
    d.rounded_rectangle([0,0,N-1,N-1], radius=int(N*0.22), fill=BG)
    # staff lines
    for i in range(5):
        y = int(N*(0.66+0.045*i)); d.line([(N*0.14,y),(N*0.86,y)], fill=LINE, width=max(1,int(N*0.012)))
    cx, cy, r = N*0.5, N*0.62, N*0.30
    w = int(N*0.085)
    d.arc([cx-r, cy-r*0.95, cx+r, cy+r*0.95], 180, 360, fill=ACCENT, width=w)
    for ang in (180, 360):  # round caps
        import math
        x = cx + r*math.cos(math.radians(ang)); y = cy + r*0.95*math.sin(math.radians(ang))
        d.ellipse([x-w/2, y-w/2, x+w/2, y+w/2], fill=ACCENT)
    dr = N*0.065; d.ellipse([cx-dr, cy-r*0.30-dr, cx+dr, cy-r*0.30+dr], fill=ACCENT)
    return im.resize((n, n), Image.LANCZOS)
os.makedirs('share/icons/AppIcon', exist_ok=True)
for n in (16,24,32,48,64,96,128,256,512,1024):
    icon(n).save(f'share/icons/AppIcon/HS_AppIcon_{n}x{n}.png')
logo = f'''<svg width="100" height="100" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">
<rect width="100" height="100" rx="22" fill="#0E1A33"/>
{''.join(f'<line x1="14" x2="86" y1="{66+4.5*i}" y2="{66+4.5*i}" stroke="#788CB4" stroke-width="1.2"/>' for i in range(5))}
{mark_svg(100,100,50,62,30,8.5)}
</svg>
'''
open('src/appshell/qml/MuseScore/AppShell/resources/app_logo.svg','w').write(logo)
splash = f'''<svg width="800" height="380" viewBox="0 0 800 380" fill="none" xmlns="http://www.w3.org/2000/svg">
<rect width="800" height="380" fill="#0E1A33"/>
{''.join(f'<line x1="60" x2="740" y1="{250+9*i}" y2="{250+9*i}" stroke="#788CB4" stroke-opacity="0.45" stroke-width="1.5"/>' for i in range(5))}
<g transform="translate(400,235) scale(3.2)">{mark_svg(0,0,0,0,30,8.5)}</g>
</svg>
'''
open('src/appshell/resources/LoadingScreen.svg','w').write(splash)
print('ok')
