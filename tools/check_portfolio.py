#!/usr/bin/env python3
"""Check local links, canonical entries, and the world/text hand-off in a release."""
import argparse
import hashlib
from html.parser import HTMLParser
import json
from math import isfinite
from pathlib import Path
from urllib.parse import parse_qs, urlsplit
from xml.etree import ElementTree as ET

import yaml

from publish_portfolio import ROOT, local_target, routes_from_source


class Page(HTMLParser):
    def __init__(self, source):
        super().__init__(convert_charrefs=True)
        self.ids = set()
        self.links = []
        self.exhibits = {}
        self.canonical = []
        self.scripts = []
        self.feed(source)
        self.close()

    def handle_starttag(self, tag, attributes):
        attrs = dict(attributes)
        if attrs.get('id'):
            self.ids.add(attrs['id'])
        self.links += [attrs[key] for key in ('href', 'src') if attrs.get(key)]
        if tag == 'script':
            self.scripts.append(attrs.get('src'))
        if tag == 'link' and attrs.get('rel') == 'canonical':
            self.canonical.append(attrs.get('href'))
        if tag == 'a' and attrs.get('data-atelier-exhibit'):
            self.exhibits[attrs['data-atelier-exhibit']] = attrs.get('href')


def contents(value):
    return value.read_bytes() if isinstance(value, Path) else value


def validate_links(routes, files, world_published):
    pages = {path: Page(contents(data).decode('utf-8')) for path, data in files.items() if path.endswith('/')}
    for path, page in pages.items():
        if page.canonical != [routes.base_url + path]:
            raise ValueError(f'{path}: wrong canonical URL')
        if path != routes.world_path and page.scripts:
            raise ValueError(f'{path}: reading pages must work without scripts')
        for href in page.links:
            target = local_target(routes, href, path)
            if target is None:
                continue
            dest, fragment = target
            if dest not in files:
                if dest == routes.world_path and world_published:
                    continue  # the publisher validates text before the shell is assembled
                if dest in routes.staged_routes:
                    continue  # the release stages these pages after this build
                raise ValueError(f'{path}: missing local destination {href!r}')
            if fragment and dest in pages and fragment not in pages[dest].ids:
                raise ValueError(f'{path}: missing anchor {href!r}')
    return pages


def check(root, require_world):
    routes = routes_from_source()
    files = {}
    for file in root.rglob('*'):
        if not file.is_file():
            continue
        route = '/' + file.relative_to(root).as_posix()
        if route.endswith('/index.html'):
            route = route.removesuffix('index.html')
        files[route] = file
    has_world = routes.world_path in files
    if require_world and not has_world:
        raise ValueError('missing Atelier entrance at /')
    pages = validate_links(routes, files, has_world)
    manifest = json.loads(files[routes.manifest_path].read_bytes())
    if manifest['base_url'] != routes.base_url or manifest['world_published'] != has_world:
        raise ValueError('manifest targets a different release')
    entries = manifest['entries']
    for entry_id, entry in entries.items():
        if entry['path'] not in pages or entry['url'] != routes.base_url + entry['path']:
            raise ValueError(f'{entry_id}: missing canonical text page')
        if 'exhibit_url' in entry:
            expected = routes.locate(entry_id)
            if (not has_world or entry.get('exhibit_id') != routes.exhibits.get(entry_id) or
                entry['exhibit_url'] != expected or pages[entry['path']].exhibits.get(entry_id) != expected or
                parse_qs(urlsplit(expected).query) != {routes.exhibit_query: [entry_id]}):
                raise ValueError(f'{entry_id}: missing reciprocal exhibit link')
    if has_world:
        raw = files[routes.world_path].read_text(encoding='utf-8')
        _, _, marker = raw.partition('window.DessendreBundle = ')
        bundle, _ = json.JSONDecoder().raw_decode(marker)
        loader = f'index.js?v={bundle["versions"]["index.js"]}'
        expected = [] if bundle['entry'] else [loader]
        if [src for src in pages[routes.world_path].scripts if src] != expected:
            raise ValueError('the front door loader does not match the entry mode and release')
        for name, version in bundle['versions'].items():
            with files['/' + name].open('rb') as asset:
                if hashlib.file_digest(asset, 'sha256').hexdigest()[:16] != version:
                    raise ValueError(f'{name}: asset does not match the entry manifest')
        navigation = yaml.safe_load((ROOT / 'world.yaml').read_text(encoding='utf-8'))['navigation']
        if set(navigation['exhibits']) != set(routes.exhibits) or any('exhibit_url' not in entries[id] for id in routes.exhibits):
            raise ValueError('world navigation and published exhibits disagree')
        rooms = set()
        for row in navigation['rooms']:
            if row['pose'][0] in rooms or not row['label']:
                raise ValueError('duplicate or unlabeled room')
            rooms.add(row['pose'][0])
        for pose in [*(row['pose'] for row in navigation['rooms']), *navigation['exhibits'].values()]:
            if len(pose) != 5 or pose[0] not in rooms or not all(type(n) in (float, int) and isfinite(n) for n in pose[1:]):
                raise ValueError(f'invalid arrival pose: {pose!r}')
    for xml, namespace, selector in (
        ('/atom.xml', 'http://www.w3.org/2005/Atom', 'entry/link'),
        ('/sitemap.xml', 'http://www.sitemaps.org/schemas/sitemap/0.9', 'url/loc'),
    ):
        root_node = ET.fromstring(files[xml].read_bytes())
        nodes = root_node.findall(selector, {'': namespace})
        targets = {local_target(routes, node.attrib.get('href', node.text), xml) for node in nodes}
        if not targets or any(target is None or target[0] not in pages for target in targets):
            raise ValueError(f'{xml}: missing or noncanonical destinations')
        if xml == '/sitemap.xml' and targets != {(path, '') for path in pages}:
            raise ValueError('sitemap does not cover every page')
    print(f'Checked {len(pages)} pages, {len(entries)} entries, local links, feed and sitemap')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('site', type=Path)
    parser.add_argument('--require-world', action='store_true')
    args = parser.parse_args()
    try:
        check(args.site, args.require_world)
    except (ValueError, KeyError, TypeError, OSError, ET.ParseError) as error:
        parser.exit(1, f'portfolio: {error}\n')


if __name__ == '__main__':
    main()
