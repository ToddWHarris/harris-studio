#!/usr/bin/env python3
"""Build the offline Harris Studio Handbook (HTML) from:
  * a local copy of the MuseScore Studio Handbook (Markdown, CC BY-SA 4.0, MuseScore Limited and contributors)
  * the Harris Studio chapters in branding/handbook/chapters and pages in branding/handbook/pages
usage: build_handbook.py <musescore-handbook-dir> <image-cache-dir> <out-dir>
The image cache maps sha1(url)[:16] -> file (see fetch notes in UPSTREAM.md). Missing images are left out.
"""
import hashlib, html, json, os, re, shutil, subprocess, sys, datetime
import markdown

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))

def cmake_var(name):
    for f in ('branding.cmake', 'version.cmake'):
        t = open(os.path.join(REPO, f)).read()
        m = re.search(r'set\(\s*' + name + r'\s+"?([^")]*)"?', t)
        if m:
            return m.group(1)
    return ''

BRAND = cmake_var('APP_BRAND_NAME') or 'Harris Studio'
CREDIT = cmake_var('APP_BRAND_CREDIT') or 'Built on MuseScore (musescore.org), GPLv3'
SRC_HOST = 'https://handbook.musescore.org/'

SKIP = {
    'about-the-handbook/editing-the-handbook', 'about-the-handbook/style-guide', 'about-the-handbook/using-gitbook',
    'introduction/download-and-installation', 'file-management/publish-to-musescore.com',
    'file-management/share-on-audio.com', 'sound-and-playback/musesounds/online-sounds', 'support/getting-help',
}
NOTES = {
    'sound-and-playback/musesounds': 'Muse Sounds need MuseHub/Muse Sounds Manager, an online account and the official MuseScore build. They are not available in ' + BRAND + '. Use SoundFonts instead (see <a href="{rel}sound-and-playback/soundfonts.html">SoundFonts</a>).',
    'sound-and-playback/working-with-vst-and-vsti': 'VST plugins are not built into this version of ' + BRAND + '.',
    'customization/language': 'Downloading language updates is switched off in ' + BRAND + '. The languages that ship with the app still work.',
    'introduction/upgrading-from-earlier-versions': BRAND + ' is updated by installing a new release, not by an online updater. See <a href="{rel}version-and-updates.html">Version and updates</a>.',
    'customization/plugins': 'Downloading plugins from musescore.org needs the network, which ' + BRAND + ' blocks by default (see <a href="{rel}hs-network-off.html">Network off</a>). Plugins you copy into the Plugins folder still work.',
    'customization/preferences': 'Preferences for updates, MuseScore.com and cloud saving are hidden or have no effect in ' + BRAND + '.',
    'file-management/opening-and-saving-scores': BRAND + ' always saves to your computer. The "save to the cloud" choices described here are not available.',
    'about-the-handbook': 'This is the offline ' + BRAND + ' edition of the handbook. Searching uses the box at the top of every page, and links marked &#8599; go to websites (they need the network).',
}
HS_CHAPTERS = [  # file stem -> output name
    ('01-speedy-entry', 'hs-speedy-entry'), ('02-musx-import', 'hs-musx-import'),
    ('03-print-score-and-parts', 'hs-print-score-and-parts'), ('04-transport-buttons', 'hs-transport-buttons'),
    ('05-palette-keys', 'hs-palette-keys'), ('06-click-and-countoff', 'hs-click-and-countoff'),
    ('07-export-parts', 'hs-export-parts'), ('08-bookmarks', 'hs-bookmarks'), ('09-modern-look', 'hs-modern-look'),
    ('10-network-off', 'hs-network-off'), ('11-add-again', 'hs-add-again'), ('12-clone-lyrics', 'hs-clone-lyrics'), ('13-page-view-styles', 'hs-page-view-styles'), ('14-studio-view', 'hs-studio-view'), ('15-sounds', 'hs-sounds'),
    ('16-plugins-command-line-remote-control', 'hs-plugins-command-line-remote-control'),
]
SECTION_NAMES = {
    'about-the-handbook': 'About the handbook', 'introduction': 'Introduction', 'navigation': 'Navigation',
    'basics': 'Basics', 'notation': 'Notation', 'idiomatic-notation': 'Idiomatic notation',
    'alternative-notation': 'Alternative notation', 'text': 'Text', 'formatting': 'Formatting',
    'file-management': 'File management', 'sound-and-playback': 'Sound and playback', 'video': 'Video',
    'customization': 'Customization', 'support': 'Support', 'appendix': 'Appendix',
}

KEEP_NAME = re.compile(r'Muse ?Hub|Muse Sounds Manager|\binstall|download', re.I)

def rebrand_text(htmltext):
    """Replace the app name in visible text only (not in tags, attributes or URLs)."""
    parts = re.split(r'(<[^>]+>)', htmltext)
    out = []
    in_code = 0
    for p in parts:
        if p.startswith('<'):
            if re.match(r'<(code|pre)\b', p):
                in_code += 1
            elif re.match(r'</(code|pre)>', p):
                in_code = max(0, in_code - 1)
            out.append(p)
        else:
            if not in_code:
                # Keep the real name in sentences about installing or Muse Hub, which describe the official app.
                segs = re.split(r'(?<=[.!?])(\s+)', p)
                p = ''.join(x if KEEP_NAME.search(x) else x.replace('MuseScore Studio', BRAND) for x in segs)
            out.append(p)
    return ''.join(out)

def clean_gitbook(md):
    md = re.sub(r'^> For the complete documentation index.*\n', '', md, flags=re.M)
    cut = md.find('\n---\n\n# Agent Instructions')
    if cut >= 0:
        md = md[:cut]
    md = re.sub(r'\{%\s*hint\s+style="(\w+)"\s*%\}', r'<div class="hint hint-\1" markdown="1">\n', md)
    md = re.sub(r'\{%\s*endhint\s*%\}', '\n</div>\n', md)
    md = re.sub(r'\{%\s*tab\s+title="([^"]*)"\s*%\}', r'\n#### \1\n', md)
    md = re.sub(r'\{%\s*embed\s+url="([^"]*)"\s*%\}', r'\n[Video on the web: \1](\1)\n', md)
    md = re.sub(r'\{%\s*endembed\s*%\}', '', md)
    md = re.sub(r'\{%[^%]*%\}', '', md)
    return md

def img_ext(path):
    with open(path, 'rb') as f:
        head = f.read(16)
    if head.startswith(b'\x89PNG'): return '.png'
    if head[:3] == b'GIF': return '.gif'
    if head[:2] == b'\xff\xd8': return '.jpg'
    if b'<svg' in open(path, 'rb').read(400) or head.startswith(b'<?xml'): return '.svg'
    return None

class Builder:
    def __init__(self, src, cache, out):
        self.src, self.cache, self.out = src, cache, out
        self.pages = []          # (path, title, section)
        self.index = []          # search index
        self.images = {}

    def local_image(self, url, page_dir):
        url = html.unescape(url)
        h = hashlib.sha1(url.encode()).hexdigest()[:16]
        f = os.path.join(self.cache, h)
        if not os.path.exists(f) or os.path.getsize(f) == 0:
            return None
        ext = img_ext(f)
        if not ext:
            return None
        name = h + ext
        dst = os.path.join(self.out, 'img', name)
        if not os.path.exists(dst):
            shutil.copyfile(f, dst)
        return os.path.relpath(os.path.join(self.out, 'img', name), page_dir)

    def fix_links(self, body, page_path):
        page_dir = os.path.dirname(os.path.join(self.out, page_path + '.html'))
        known = set(p for p, _, _ in self.pages)

        def img(m):
            rel = self.local_image(m.group(2), page_dir)
            if rel:
                return m.group(1) + rel + m.group(3)
            return m.group(1) + m.group(3).replace('"', '') + '" data-missing="1'  # drop remote image
        body = re.sub(r'(<img[^>]*?\bsrc=")(https?://[^"]+)(")', img, body)
        body = re.sub(r'<img[^>]*data-missing="1"[^>]*>', '', body)
        # GitBook-relative assets that are not in the local copy
        body = re.sub(r'<img[^>]*src="(?:\.\./)*\.gitbook/[^"]*"[^>]*>', '', body)

        def link(m):
            href = html.unescape(m.group(1))
            if href.startswith(SRC_HOST):
                rest = href[len(SRC_HOST):]
                rest, _, frag = rest.partition('#')
                rest = rest.split('?')[0]
                if rest.endswith('.md'): rest = rest[:-3]
                if rest in ('readme', ''): rest = 'index'
                if rest in known or rest == 'index':
                    target = os.path.relpath(os.path.join(self.out, rest + '.html'), page_dir)
                    return 'href="%s%s"' % (target, '#' + frag if frag else '')
                if rest == 'support/getting-help':
                    return 'href="%s"' % os.path.relpath(os.path.join(self.out, 'ask-for-help.html'), page_dir)
            if href.startswith('http'):
                return 'href="%s" class="external" target="_blank" rel="noopener"' % html.escape(href)
            return m.group(0)
        body = re.sub(r'href="([^"]+)"', link, body)
        return body

    def md_to_html(self, md):
        return markdown.markdown(md, extensions=['tables', 'fenced_code', 'md_in_html', 'attr_list', 'toc', 'sane_lists'])

    def write_page(self, path, title, body, footer, section=''):
        depth = path.count('/')
        rel = '../' * depth
        nav = ('<a href="{r}index.html">Handbook home</a> · <a href="{r}getting-started.html">Getting started</a> · '
               '<a href="{r}keyboard-shortcuts.html">Shortcuts</a> · <a href="{r}ask-for-help.html">Ask for help</a>').format(r=rel)
        doc = f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(title) if title.endswith(BRAND + ' Handbook') else html.escape(title) + ' - ' + BRAND + ' Handbook'}</title>
<link rel="stylesheet" href="{rel}style.css"></head>
<body><header><a class="brand" href="{rel}index.html"><img src="{rel}icon.png" alt="">{BRAND} Handbook</a>
<nav>{nav}</nav><input id="q" type="search" placeholder="Search the handbook" data-root="{rel}"></header>
<div id="results"></div>
<main>{('<p class="section">' + html.escape(section) + '</p>') if section else ''}
{body}
</main><footer>{footer}</footer>
<script src="{rel}search-index.js"></script><script src="{rel}search.js"></script></body></html>
'''
        dst = os.path.join(self.out, path + '.html')
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'w').write(doc)
        text = re.sub(r'<[^>]+>', ' ', body)
        text = re.sub(r'\s+', ' ', html.unescape(text))
        self.index.append({'u': path + '.html', 't': title, 's': section, 'x': text[:6000]})

    def adapted_footer(self, path):
        url = SRC_HOST + path + ('' if path else 'readme')
        return (f'Adapted from the <a class="external" href="{url}" target="_blank" rel="noopener">MuseScore Studio Handbook</a> '
                '© MuseScore Limited and contributors, licensed <a class="external" href="https://creativecommons.org/licenses/by-sa/4.0/" '
                f'target="_blank" rel="noopener">CC BY-SA 4.0</a>. Changes: the app name is changed to {BRAND}, the page is converted to offline HTML, '
                f'images are stored locally, and {BRAND} notes are added. This adapted page is also CC BY-SA 4.0. '
                f'<a href="{"../" * path.count("/")}license.html">License and attribution</a>.')

    def own_footer(self, path):
        return (f'{BRAND} documentation, © 2026 Todd W Harris, licensed CC BY-SA 4.0. {CREDIT}. '
                f'<a href="{"../" * path.count("/")}license.html">License and attribution</a>.')

    def run(self):
        if os.path.exists(self.out):
            shutil.rmtree(self.out)
        os.makedirs(os.path.join(self.out, 'img'))
        # page list from llms.txt (English US section)
        llms = open(os.path.join(self.src, 'llms.txt')).read()
        sec = llms.split('## English (US)', 1)[1].split('\n## ', 1)[0]
        entries = re.findall(r'- \[([^\]]+)\]\(https://handbook\.musescore\.org/([^)]+)\.md\)', sec)
        for title, path in entries:
            if path == 'readme' or path in SKIP:
                continue
            if not os.path.exists(os.path.join(self.src, path + '.md')):
                continue
            self.pages.append((path, title, SECTION_NAMES.get(path.split('/')[0], '')))
        known_hs = [o for _, o in HS_CHAPTERS]
        for _, o in HS_CHAPTERS:
            self.pages.append((o, '', BRAND + ' features'))
        for p in ('getting-started', 'ask-for-help', 'accessibility', 'keyboard-shortcuts', 'version-and-updates', 'license'):
            self.pages.append((p, '', ''))

        # MuseScore handbook pages
        for path, title, section in [p for p in self.pages if p[0] not in known_hs and os.path.exists(os.path.join(self.src, p[0] + '.md'))]:
            md = clean_gitbook(open(os.path.join(self.src, path + '.md')).read())
            body = rebrand_text(self.md_to_html(md))
            note = NOTES.get(path)
            if note:
                body = '<div class="hint hint-hs"><b>' + BRAND + ' note:</b> ' + note.format(rel='../' * path.count('/')) + '</div>\n' + body
            body = self.fix_links(body, path)
            self.write_page(path, title, body, self.adapted_footer(path), section)

        # Harris Studio chapters and pages
        hs_titles = []
        for stem, outname in HS_CHAPTERS:
            md = open(os.path.join(HERE, 'chapters', stem + '.md')).read()
            title = md.splitlines()[0].lstrip('# ').strip()
            hs_titles.append((outname, title))
            self.write_page(outname, title, self.md_to_html(md), self.own_footer(outname), BRAND + ' features')
        for stem in ('getting-started', 'ask-for-help', 'accessibility'):
            md = open(os.path.join(HERE, 'pages', stem + '.md')).read()
            title = md.splitlines()[0].lstrip('# ').strip()
            self.write_page(stem, title, self.md_to_html(md), self.own_footer(stem))
        self.write_shortcuts()
        self.write_version()
        self.write_license()
        self.write_index(hs_titles)
        self.write_assets()
        print('pages:', len(self.index), 'images:', len(os.listdir(os.path.join(self.out, 'img'))))

    def write_shortcuts(self):
        data = json.load(open(os.path.join(REPO, 'src/app/configs/data/shortcuts.json')))
        rows = []
        for scope in data:
            sc = scope.get('scope', '')
            for s in scope.get('shortcuts', []):
                seqs = s.get('sequences') or []
                if not seqs:
                    continue
                cmd = s['command'].replace('command://', '')
                name = cmd.replace('/', ': ', 1).replace('-', ' ').replace('/', ' ')
                name = {'app: online handbook': 'app: handbook (offline)'}.get(name, name)
                note = ' <span class="tag">' + BRAND + '</span>' if ('_comment' in s or 'speedy' in cmd or 'bookmark' in cmd or 'key-slot' in cmd or sc == 'NOTATION_SPEEDY_ENTRY') else ''
                rows.append((sc, name, ', '.join('<kbd>%s</kbd>' % html.escape(q) for q in seqs), note))
        scopes = {}
        for r in rows:
            scopes.setdefault(r[0], []).append(r)
        body = ['<h1>Keyboard shortcuts list</h1>',
                '<p>These are the default shortcuts of this ' + BRAND + ' build, read from its shortcut file. Items tagged '
                '<span class="tag">' + BRAND + '</span> are additions. Change any of them in <b>Edit &gt; Preferences &gt; Shortcuts</b>; '
                'your own changes are not shown here. The <a href="basics/default-keyboard-shortcuts.html">handbook page on default shortcuts</a> '
                'explains the common ones.</p>']
        order = ['APP', 'NOTATION', 'NOTATION_SPEEDY_ENTRY', 'PLAYBACK']
        for sc in sorted(scopes, key=lambda s: (order.index(s) if s in order else 99, s)):
            label = {'NOTATION_SPEEDY_ENTRY': 'Speedy Entry (only while the Speedy Entry button is on)'}.get(sc, sc.replace('_', ' ').title())
            body.append('<h2>%s</h2><table><tr><th>Command</th><th>Keys</th></tr>' % html.escape(label))
            for _, name, keys, note in sorted(scopes[sc], key=lambda r: r[1]):
                body.append('<tr><td>%s%s</td><td>%s</td></tr>' % (html.escape(name), note, keys))
            body.append('</table>')
        self.write_page('keyboard-shortcuts', 'Keyboard shortcuts list', '\n'.join(body), self.own_footer('keyboard-shortcuts'))

    def write_version(self):
        def git(*a):
            try:
                return subprocess.check_output(['git', '-C', REPO] + list(a), text=True, stderr=subprocess.DEVNULL).strip()
            except Exception:
                return 'unknown'
        ver = '.'.join(cmake_var(v) for v in ('MUSE_APP_VERSION_MAJOR', 'MUSE_APP_VERSION_MINOR', 'MUSE_APP_VERSION_PATCH')).strip('.') or 'unknown'
        upstream = git('rev-parse', 'upstream')
        head = git('rev-parse', '--short', 'HEAD')
        branch = git('rev-parse', '--abbrev-ref', 'HEAD')
        when = datetime.datetime.now().strftime('%B %d, %Y %H:%M')
        body = f'''<h1>Version and updates</h1>
<div class="hint hint-hs">{BRAND} does not check for updates online. New versions are published as releases on the project page, built on top of
newer MuseScore Studio releases. Nothing on this page used the network.</div>
<table>
<tr><th>App</th><td>{BRAND} {ver} early release</td></tr>
<tr><th>Built on</th><td>MuseScore Studio {ver} development line, upstream commit <code>{upstream[:12]}</code> (git ref <code>upstream</code>)</td></tr>
<tr><th>{BRAND} source</th><td>branch <code>{branch}</code>, commit <code>{head}</code></td></tr>
<tr><th>Handbook built</th><td>{when} (Eastern time)</td></tr>
</table>
<h2>How to get a newer version</h2>
<ol><li>Download the newer release from the project page on GitHub (github.com/ToddWHarris/harris-studio). Each release is built on a newer
MuseScore Studio release (see <code>UPSTREAM.md</code> in the app folder), passes the tests, and comes with a checksum.</li>
<li>Unpack the new bundle next to the old one. Your settings in <code>~/.config/HarrisStudio</code> carry over.</li></ol>
<p>The exact version and build date of the running app are in <b>Help &gt; About {BRAND}</b>.</p>'''
        self.write_page('version-and-updates', 'Version and updates', body, self.own_footer('version-and-updates'))

    def write_license(self):
        body = f'''<h1>License and attribution</h1>
<h2>The handbook</h2>
<p>Most of this handbook is adapted from the <a class="external" href="https://handbook.musescore.org/" target="_blank" rel="noopener">MuseScore Studio Handbook</a>
© MuseScore Limited and contributors, licensed under the
<a class="external" href="https://creativecommons.org/licenses/by-sa/4.0/" target="_blank" rel="noopener">Creative Commons Attribution-ShareAlike 4.0 International License (CC BY-SA 4.0)</a>.
Except where otherwise noted, its text and images are MuseScore Limited and contributors' work.</p>
<p><b>Changes made for {BRAND}:</b> the app name "MuseScore Studio" is replaced with "{BRAND}" where the text describes the app;
pages about online services that {BRAND} does not include were left out (publishing to MuseScore.com, sharing on Audio.com,
online sounds, download and installation, editing the handbook online) or marked with a note; GitBook layout tags were converted to
plain HTML; images were downloaded and stored locally; links between pages point to the local copies; search was added.
Each adapted page links to its original.</p>
<p>The {BRAND} chapters (the "{BRAND} features" section, Getting started, Ask for help, Accessibility, Version and updates and the
keyboard shortcuts list) are © 2026 Todd W Harris. They are original text, written without copying any other manual, and are
released under the same CC BY-SA 4.0 license. Finale is mentioned only to compare behavior; no Finale documentation text is used.</p>
<p>You may share and adapt this handbook under CC BY-SA 4.0: give appropriate credit, link to the license, say what was changed,
and share your adaptations under the same license. {BRAND} is built on MuseScore Studio but is not affiliated with or endorsed by MuseScore Limited or Muse Group.</p>
<h2>The app</h2>
<p>{BRAND} is free software under the GNU General Public License version 3. {CREDIT}. MuseScore Studio is © MuseScore Limited and
others. See <code>LICENSE.txt</code>, <code>SOURCE.md</code> and the <code>licenses/</code> folder in the app folder. The toolbar
icons are from Lucide (ISC license).</p>'''
        self.write_page('license', 'License and attribution', body, self.own_footer('license'))

    def write_index(self, hs_titles):
        secs = {}
        for path, title, section in self.pages:
            if section and not path.startswith('hs-'):
                secs.setdefault(section, []).append((path, title))
        out = [f'<h1>{BRAND} Handbook</h1>',
               f'<p class="lead">Everything you need to know about {BRAND}, offline. {BRAND} is music notation software built on MuseScore Studio.</p>',
               '<div class="cards"><a class="card" href="getting-started.html"><b>Getting started</b><span>Your first score in five steps</span></a>'
               '<a class="card" href="keyboard-shortcuts.html"><b>Keyboard shortcuts</b><span>Every default key</span></a>'
               '<a class="card" href="ask-for-help.html"><b>Ask for help</b><span>Where to get help</span></a>'
               '<a class="card" href="version-and-updates.html"><b>Version and updates</b><span>What you are running</span></a></div>',
               f'<h2 id="harris-studio-features">{BRAND} features</h2><ul class="toc">']
        for o, t in hs_titles:
            out.append(f'<li><a href="{o}.html">{html.escape(t)}</a></li>')
        out.append('</ul>')
        for section in SECTION_NAMES.values():
            if section not in secs:
                continue
            out.append(f'<h2>{html.escape(section)}</h2><ul class="toc">')
            for path, title in secs[section]:
                out.append(f'<li><a href="{path}.html">{html.escape(title).replace("MuseScore Studio", BRAND)}</a></li>')
            out.append('</ul>')
        out.append('<p class="small"><a href="license.html">License and attribution</a>: adapted from the MuseScore Studio Handbook, CC BY-SA 4.0.</p>')
        foot = self.own_footer('') + ' Handbook chapters adapted from the MuseScore Studio Handbook © MuseScore Limited and contributors, CC BY-SA 4.0.'
        self.write_page('index', BRAND + ' Handbook', '\n'.join(out), foot)

    def write_assets(self):
        shutil.copyfile(os.path.join(HERE, 'style.css'), os.path.join(self.out, 'style.css'))
        shutil.copyfile(os.path.join(HERE, 'search.js'), os.path.join(self.out, 'search.js'))
        icon = os.path.join(REPO, 'share/icons/AppIcon/HS_AppIcon_64x64.png')
        if not os.path.exists(icon):
            icon = os.path.join(REPO, 'share/icons/AppIcon/HS_AppIcon_96x96.png')
        shutil.copyfile(icon, os.path.join(self.out, 'icon.png'))
        with open(os.path.join(self.out, 'search-index.js'), 'w') as f:
            f.write('window.HS_INDEX = ' + json.dumps(self.index) + ';\n')

if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    Builder(*sys.argv[1:]).run()
