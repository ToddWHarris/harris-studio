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
        m = re.search(r'set\(\s*' + name + r'\s+"([^"]*)"', t) or re.search(r'set\(\s*' + name + r'\s+([^)\s]*)', t)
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
    'about-the-handbook': 'This is the offline ' + BRAND + ' edition of the handbook. Searching uses the box at the top of every page. Every link stays inside this offline handbook; links that pointed to websites in the original now point to the matching local page or are plain text.',
}
HS_CHAPTERS = [  # file stem -> output name
    ('01-speedy-entry', 'hs-speedy-entry'), ('02-musx-import', 'hs-musx-import'),
    ('03-print-score-and-parts', 'hs-print-score-and-parts'), ('04-transport-buttons', 'hs-transport-buttons'),
    ('05-palette-keys', 'hs-palette-keys'), ('06-click-and-countoff', 'hs-click-and-countoff'),
    ('07-export-parts', 'hs-export-parts'), ('08-bookmarks', 'hs-bookmarks'), ('09-modern-look', 'hs-modern-look'),
    ('10-network-off', 'hs-network-off'), ('11-add-again', 'hs-add-again'), ('12-clone-lyrics', 'hs-clone-lyrics'), ('13-page-view-styles', 'hs-page-view-styles'), ('14-studio-view', 'hs-studio-view'), ('15-sounds', 'hs-sounds'),
    ('16-plugins-command-line-remote-control', 'hs-plugins-command-line-remote-control'),
    ('17-autosave-and-recovery', 'hs-autosave-and-recovery'),
    ('18-scrub-playback', 'hs-scrub-playback'),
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
    # Online videos embedded in the source are left out: the offline handbook cannot play them.
    md = re.sub(r'\{%\s*embed\s+url=.*?%\}\n?', '', md)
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

# Old or moved MuseScore web addresses that have a matching page in this offline handbook.
# Anything not listed here, and not a handbook.musescore.org page we include, becomes plain text.
OLD_LINKS = {
    'https://musescore.org/en/handbook/3/fonts': 'appendix/music-fonts',
    'https://musescore.org/en/handbook/3/entering-and-editing-percussion-notation': 'idiomatic-notation/percussion/inputting-percussion-notation',
    'https://musescore.org/en/handbook/3/entering-and-editing-percussion-notation#notehead': 'idiomatic-notation/percussion/inputting-percussion-notation',
    'https://musescore.org/en/handbook/3/soundfonts-and-sfz-files': 'sound-and-playback/soundfonts',
    'https://musescore.org/en/handbook/3/soundfonts-and-sfz-files#list': 'sound-and-playback/soundfonts',
    'https://musescore.org/en/handbook/3/soundfonts-and-sfz-files#soundfonts': 'sound-and-playback/soundfonts',
    'https://musescore.org/en/handbook/3/synthesizer': 'sound-and-playback/mixer',
    'https://musescore.org/en/handbook/3/instruments-staff-setup-and-templates': 'basics/setting-up-your-score',
    'https://musescore.org/en/handbook/3/command-line-options': 'appendix/command-line-usage',
    'https://musescore.org/en/handbook/3/clefs': 'notation/pitch/clefs',
    'https://musescore.org/en/handbook/3/dynamics#soundlevel': 'notation/expressive-markings/dynamics-and-hairpins',
    'https://musescore.org/en/handbook/3/palettes': 'basics/using-the-palettes',
    'https://musescore.org/en/handbook/3/revert-factory-settings': 'support/revert-to-factory-settings',
    'https://musescore.org/en/handbook/3/preferences#shortcuts': 'customization/keyboard-shortcuts',
    'https://musescore.org/en/handbook/3/preferences#default-files': 'customization/preferences',
    'https://musescore.org/en/handbook/3/layout-and-formatting': 'formatting/page-layout-concepts',
    'https://musescore.org/en/handbook/3/layout-and-formatting#concept3': 'formatting/page-layout-concepts',
    'https://musescore.org/en/handbook/3/layout-and-formatting#save-and-load-style': 'customization/templates-and-styles',
    'https://musescore.org/en/handbook/3/file-formats': 'file-management/opening-and-saving-scores',
    'https://musescore.org/en/handbook/3/file-formats#musescore-native-format': 'file-management/opening-and-saving-scores',
    'https://musescore.org/en/handbook/3/file-formats#musicxml': 'file-management/working-with-musicxml-files',
    'https://musescore.org/en/handbook/3/file-formats#compressed-musicxml': 'file-management/working-with-musicxml-files',
    'https://musescore.org/en/handbook/3/file-formats#midi': 'sound-and-playback/working-with-midi',
    'https://musescore.org/en/handbook/3/file-formats#share-with-other-software': 'file-management/file-export',
    'https://musescore.org/en/handbook/3/text-styles-and-properties': 'text/formatting-text',
    'https://musescore.org/en/handbook/3/text-editing': 'text/entering-and-editing-text',
    'https://musescore.org/node/332987': 'appendix/all-keyboard-shortcuts',
    'https://musescore.org/node/278642': 'basics/properties-panel',
    'https://musescore.org/node/329664': 'basics/properties-panel',
    'https://musescore.org/node/330537#views': 'navigation/navigating-your-score',
    'https://musescore.org/node/330537#status-bar': 'navigation/navigating-your-score',
    'https://musescore.org/node/329716#transposing-instruments': 'notation/pitch/transposition',
    'https://musescore.org/node/329738#play-position-and-tempo': 'sound-and-playback/playback-controls',
    'https://musescore.org/node/329738#other-commands': 'sound-and-playback/playback-controls',
    'https://musescore.org/node/329704': 'notation/expressive-markings/breaths-and-pauses',
    'https://musescore.org/node/329665#instrument-settings': 'notation/instruments-staves-and-systems/staff-part-properties',
    'https://musescore.org/node/278590#text-edit-mode': 'text/entering-and-editing-text',
    'https://github.com/shoogle/Handbook/blob/main/docs/text/README.md': 'text/entering-and-editing-text',
    'https://github.com/shoogle/Handbook/blob/main/docs/text/broken-reference/README.md': 'notation/expressive-markings/dynamics-and-hairpins',
    'https://creativecommons.org/licenses/by-sa/4.0': 'cc-by-sa-4.0',
    'https://github.com/shoogle/Handbook/blob/main/docs/formatting/README.md': 'formatting/page-layout-concepts',
    'https://github.com/shoogle/Handbook/blob/main/docs/customization/README.md': 'customization/preferences',
    'https://musescore.org/en/node/335842': 'hs-autosave-and-recovery',
    'https://musescore.org/en/node/52116': 'file-management/backup-and-recovered-files',
}

def is_address(text):
    t = html.unescape(text).strip()
    return bool(re.match(r'^(https?://|www\.)', t)) or bool(re.match(r'^[a-z0-9.-]+\.(org|com|io|net)(/|$)', t))


def host_of(href):
    return re.sub(r'^https?://', '', href).split('/')[0]


class Builder:
    def __init__(self, src, cache, out):
        self.src, self.cache, self.out = src, cache, out
        self.pages = []          # (path, title, section)
        self.index = []          # search index
        self.images = {}
        self.stats = {}
        self.mapped = []
        self.plain = []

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

    def local_for_external(self, href, known):
        """Map an external handbook link to a local page path (without .html), or None."""
        u = href.split('#')[0].split('?')[0]
        frag = href.partition('#')[2]
        path = None
        m = re.match(r'https?://handbook\.musescore\.org/(.*)$', u)
        if m:
            path = m.group(1)
        m = re.match(r'https?://musescore\.gitbook\.io/musescore-studio-handbook/(.*)$', u)
        if m:
            path = m.group(1)
        if path is not None:
            if path.endswith('.md'):
                path = path[:-3]
            path = path.rstrip('/')
            if path in ('readme', ''):
                path = 'index'
            if path == 'about-the-handbook/license':
                return 'license', ''
            if path == 'support/getting-help':
                return 'ask-for-help', ''
            if path in known:
                return path, frag
            return None
        key = u.replace('http://', 'https://').rstrip('/') + ('#' + frag if frag else '')
        base = u.replace('http://', 'https://').rstrip('/')
        for k in (key, base):
            if k in OLD_LINKS:
                t = OLD_LINKS[k]
                if t and (t in known or t in ('license', 'ask-for-help', 'index', 'cc-by-sa-4.0')):
                    tp, _, tf = t.partition('#')
                    return tp, tf
        return None

    def page_title(self, path):
        for p, title, _ in self.pages:
            if p == path and title:
                return title.replace('MuseScore Studio', BRAND)
        special = {'license': 'Credits and licenses', 'index': BRAND + ' Handbook', 'ask-for-help': 'Ask for help'}
        if path in special:
            return special[path]
        f = os.path.join(self.src, path + '.md')
        if os.path.exists(f):
            for line in open(f):
                if line.startswith('# '):
                    return line[2:].strip().replace('MuseScore Studio', BRAND)
        return path.rsplit('/', 1)[-1].replace('-', ' ').capitalize()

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
        # Dark-mode picture alternatives point at GitBook's servers: drop them, the local image is used.
        n_src = len(re.findall(r'<source\b[^>]*\bsrcset="https?://', body))
        body = re.sub(r'<source\b[^>]*\bsrcset="https?://[^"]*"[^>]*>', '', body)
        self.stats['remote_picture_sources_removed'] = self.stats.get('remote_picture_sources_removed', 0) + n_src

        def rel_to(target, frag):
            r = os.path.relpath(os.path.join(self.out, target + '.html'), page_dir)
            return r + ('#' + frag if frag else '')

        def link(m):
            href = html.unescape(m.group(1))
            if href.startswith(SRC_HOST):
                rest = href[len(SRC_HOST):]
                rest, _, frag = rest.partition('#')
                rest = rest.split('?')[0]
                if rest.endswith('.md'): rest = rest[:-3]
                if rest in ('readme', ''): rest = 'index'
                if rest in known or rest == 'index':
                    return 'href="%s%s"' % (rel_to(rest, ''), '#' + frag if frag else '')
                if rest == 'support/getting-help':
                    return 'href="%s"' % rel_to('ask-for-help', '')
            if href.startswith('http'):
                return 'href="%s" class="external" target="_blank" rel="noopener"' % html.escape(href)
            return m.group(0)
        body = re.sub(r'href="([^"]+)"', link, body)

        # Offline only: no link may open a website. External links go to the matching local page,
        # or become plain text.
        def anchor(m):
            attrs, inner = m.group(1), m.group(2)
            hm = re.search(r'href="([^"]*)"', attrs)
            if not hm:
                return m.group(0)
            href = html.unescape(hm.group(1))
            if not re.match(r'https?://', href):
                return m.group(0)
            text = re.sub(r'<[^>]+>', '', inner).strip()
            self.stats['external_before'] = self.stats.get('external_before', 0) + 1
            if text.startswith('Video on the web:'):
                # Embedded online videos are not part of the offline handbook.
                self.stats['video_links_removed'] = self.stats.get('video_links_removed', 0) + 1
                return ''
            tgt = self.local_for_external(href, known)
            if tgt:
                self.stats['mapped_local'] = self.stats.get('mapped_local', 0) + 1
                if is_address(text):
                    # Show the local page title instead of the old web address.
                    inner = html.escape(self.page_title(tgt[0]))
                self.mapped.append((page_path, href, tgt[0] + ('#' + tgt[1] if tgt[1] else ''), text))
                return '<a href="%s">%s</a>' % (html.escape(rel_to(tgt[0], tgt[1])), inner)
            self.stats['plain_text'] = self.stats.get('plain_text', 0) + 1
            self.plain.append((page_path, href, text))
            if is_address(text):
                # The link text was the web address itself: show the host only, as plain text.
                return '<span class="weblink">' + html.escape(host_of(href)) + '</span>'
            return inner
        body = re.sub(r'<a\b([^>]*)>(.*?)</a>', anchor, body, flags=re.S)
        # Local links whose visible text is an old web address: show the page title instead.
        def local_anchor(m):
            attrs, inner = m.group(1), m.group(2)
            hm = re.search(r'href="([^"#]*)', attrs)
            text = re.sub(r'<[^>]+>', '', inner).strip()
            if not hm or not is_address(text) or re.match(r'https?://', html.unescape(hm.group(1))):
                return m.group(0)
            tgt = os.path.normpath(os.path.join(page_dir, html.unescape(hm.group(1))))
            rel = os.path.relpath(tgt, self.out)
            if not rel.endswith('.html'):
                return m.group(0)
            self.stats['local_link_address_text_retitled'] = self.stats.get('local_link_address_text_retitled', 0) + 1
            return '<a' + attrs + '>' + html.escape(self.page_title(rel[:-5])) + '</a>'
        body = re.sub(r'<a\b([^>]*)>(.*?)</a>', local_anchor, body, flags=re.S)
        # Video paragraphs that are now empty
        body = re.sub(r'<p>\s*</p>\n?', '', body)
        body = re.sub(r'<li>\s*</li>\n?', '', body)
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
        rel = "../" * path.count("/")
        return (f'Adapted from the MuseScore Studio Handbook, &copy; MuseScore Limited and contributors, CC BY-SA 4.0 (modified). '
                f'<a href="{rel}license.html">Credits and licenses</a>.')

    def own_footer(self, path):
        return (f'{BRAND} documentation, &copy; 2026 Todd W Harris, licensed CC BY-SA 4.0. {self.credit_text()}. '
                f'<a href="{"../" * path.count("/")}license.html">Credits and licenses</a>.')

    def credit_text(self):
        # The brand credit line names musescore.org; keep it as plain text without making it a link.
        return html.escape(CREDIT)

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
        self.write_what_changed()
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
                'explains the common ones.</p>',
                '<p>Scrub playback is not in the list because it is made of held keys: hold <kbd>Ctrl+Space</kbd> (all staves) or '
                '<kbd>Ctrl+Shift+Space</kbd> (the staff under the pointer) and point at the music. See '
                '<a href="hs-scrub-playback.html">Scrub playback</a>.</p>']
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
<p>The exact version and build date of the running app are in <b>Help &gt; About {BRAND}</b>.</p>
<h2>What changed</h2>
<p>Every fix and improvement {BRAND} adds compared with MuseScore, by version and date: <a href="what-changed.html">What changed</a>.</p>'''
        self.write_page('version-and-updates', 'Version and updates', body, self.own_footer('version-and-updates'))

    def write_what_changed(self):
        # Revision notes: pages/what-changed.md, linked from Version and updates (LF-37).
        md = open(os.path.join(HERE, 'pages', 'what-changed.md')).read()
        body = self.md_to_html(md)
        body += '<p><a href="version-and-updates.html">Back to Version and updates</a></p>'
        self.write_page('what-changed', 'What changed', body, self.own_footer('what-changed'))

    def write_license(self):
        body = f"""<h1>Credits and licenses</h1>
<h2>The handbook</h2>
<p>Most of this handbook is adapted from the <b>MuseScore Studio Handbook</b>, &copy; MuseScore Limited and contributors,
licensed under the <b>Creative Commons Attribution-ShareAlike 4.0 International License (CC BY-SA 4.0)</b>.
Except where otherwise noted, its text and images are MuseScore Limited and contributors' work.</p>
<p>Source: the MuseScore Studio Handbook, published on the web at handbook.musescore.org (written here as plain text, because this
handbook works offline and does not link to websites).</p>
<p><b>Changes made for {BRAND}:</b> the app name "MuseScore Studio" is replaced with "{BRAND}" where the text describes the app;
pages about online services that {BRAND} does not include were left out (publishing to MuseScore.com, sharing on Audio.com,
online sounds, download and installation, editing the handbook online) or marked with a note; GitBook layout tags were converted to
plain HTML; images were downloaded and stored locally; links between pages point to the local copies, and links to websites were
pointed at the matching local page or turned into plain text; search was added.
Each adapted page says that it is adapted from the MuseScore Studio Handbook and links to this page.</p>
<p>The {BRAND} chapters (the "{BRAND} features" section, Getting started, Ask for help, Accessibility, Version and updates, What changed
and the keyboard shortcuts list) are &copy; 2026 Todd W Harris. They are original text, written without copying any other manual, and are
released under the same CC BY-SA 4.0 license. Finale is mentioned only to compare behavior; no Finale documentation text is used.</p>
<p>You may share and adapt this handbook under CC BY-SA 4.0: give appropriate credit, say what was changed,
and share your adaptations under the same license. The full license text is included here:
<a href="cc-by-sa-4.0.html">Creative Commons Attribution-ShareAlike 4.0 International license text</a>.
{BRAND} is built on MuseScore Studio but is not affiliated with or endorsed by MuseScore Limited or Muse Group.</p>
<h2>The app</h2>
<p>{BRAND} is free software under the GNU General Public License version 3. {self.credit_text()}. MuseScore Studio is &copy; MuseScore Limited and
others. See <code>LICENSE.txt</code>, <code>SOURCE.md</code> and the <code>licenses/</code> folder in the app folder. The toolbar
icons are from Lucide (ISC license).</p>"""
        self.write_page('license', 'Credits and licenses', body, self.own_footer('license'))
        self.write_cc_license()

    def write_cc_license(self):
        src = os.path.join(HERE, 'CC-BY-SA-4.0.txt')
        text = open(src).read()
        body = ('<h1>Creative Commons Attribution-ShareAlike 4.0 International license text</h1>'
                '<p>This is the full text of the license that covers this handbook, included so it can be read offline.</p>'
                '<pre class="license-text">' + html.escape(text) + '</pre>'
                '<p><a href="license.html">Back to Credits and licenses</a></p>')
        self.write_page('cc-by-sa-4.0', 'CC BY-SA 4.0 license text', body, self.own_footer('cc-by-sa-4.0'))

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
        out.append('<p class="small"><a href="license.html">Credits and licenses</a>: adapted from the MuseScore Studio Handbook, CC BY-SA 4.0.</p>')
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
