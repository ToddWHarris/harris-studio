#!/usr/bin/env python3
"""Download the MuseScore Studio Handbook source that build_handbook.py needs.

usage: fetch_handbook_source.py <musescore-handbook-dir> <image-cache-dir> [--no-images] [--limit N]

The MuseScore Studio Handbook (https://handbook.musescore.org/, CC BY-SA 4.0, MuseScore Limited and
contributors) is published with GitBook. GitBook serves a page index at /llms.txt and the Markdown source of
every page at the page URL plus ".md". This script saves llms.txt and the English (US) pages under the same
paths, for example <dir>/basics/entering-notes-and-rests.md, and stores each image under sha1(url)[:16] in the
image cache, which is the layout build_handbook.py reads.
"""
import hashlib, html, os, re, sys, time, urllib.request

HOST = 'https://handbook.musescore.org/'
UA = {'User-Agent': 'harris-studio-handbook-fetch/1.0'}

def get(url):
    for attempt in range(3):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=60) as r:
                return r.read()
        except Exception as e:
            err = e
            time.sleep(2 * (attempt + 1))
    print('failed:', url, err, file=sys.stderr)
    return None

def main():
    args = [a for a in sys.argv[1:]]
    no_images = '--no-images' in args
    limit = None
    if '--limit' in args:
        limit = int(args[args.index('--limit') + 1])
        del args[args.index('--limit'):args.index('--limit') + 2]
    args = [a for a in args if not a.startswith('--')]
    if len(args) != 2:
        sys.exit(__doc__)
    src, cache = args
    os.makedirs(src, exist_ok=True)
    os.makedirs(cache, exist_ok=True)
    llms = get(HOST + 'llms.txt')
    if not llms:
        sys.exit('could not download ' + HOST + 'llms.txt')
    open(os.path.join(src, 'llms.txt'), 'wb').write(llms)
    sec = llms.decode().split('## English (US)', 1)[1].split('\n## ', 1)[0]
    paths = re.findall(r'\]\(https://handbook\.musescore\.org/([^)]+)\.md\)', sec)
    if limit:
        paths = paths[:limit]
    images = set()
    for i, path in enumerate(paths, 1):
        md = get(HOST + path + '.md')
        if md is None:
            continue
        dst = os.path.join(src, path + '.md')
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'wb').write(md)
        text = md.decode('utf-8', 'replace')
        images.update(re.findall(r'!\[[^\]]*\]\((https?://[^)\s]+)', text))
        images.update(re.findall(r'<img[^>]*\ssrc="(https?://[^"]+)"', text))
        print(f'[{i}/{len(paths)}] {path}')
    if no_images:
        return
    for url in sorted(images):
        url = html.unescape(url)
        f = os.path.join(cache, hashlib.sha1(url.encode()).hexdigest()[:16])
        if os.path.exists(f) and os.path.getsize(f) > 0:
            continue
        data = get(url)
        if data:
            open(f, 'wb').write(data)
    print('pages:', len(paths), 'images:', len(images))

if __name__ == '__main__':
    main()
