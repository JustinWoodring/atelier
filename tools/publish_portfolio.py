#!/usr/bin/env python3
"""Publish the Atelier's script-free text routes into an empty staging directory."""

import argparse
from dataclasses import dataclass
from datetime import date, datetime, time, timezone
from html import escape
import json
from pathlib import Path
import re
import shutil
import tomllib
from urllib.parse import quote, unquote, urlencode, urljoin, urlsplit, urlunsplit
from xml.etree import ElementTree as ET

from markdown_it import MarkdownIt

ROOT = Path(__file__).resolve().parents[1]
CONTENT = ROOT / "content"
SOURCE = ROOT / "portfolio"


@dataclass(frozen=True)
class Routes:
    base_url: str
    world_path: str
    portfolio_path: str
    manifest_path: str
    exhibit_query: str
    author: str
    exhibits: dict[str, str]
    staged_routes: tuple[str, ...]  # pages the release stages from other sources after this build

    def locate(self, entry_id):
        return f"{self.world_path}?{urlencode({self.exhibit_query: entry_id})}"


def routes_from_source():
    source = tomllib.loads((CONTENT / "publishing.toml").read_text(encoding="utf-8"))
    routes = Routes(**{**source, "staged_routes": tuple(source["staged_routes"])})
    origin = urlsplit(routes.base_url)
    if origin.scheme != "https" or not origin.hostname or routes.base_url != f"https://{origin.netloc}":
        raise ValueError("publishing.toml: base_url must be a bare HTTPS origin")
    if routes.world_path != "/":
        raise ValueError("publishing.toml: Atelier's entrance must be the root route")
    if not re.fullmatch(r"/[a-z0-9-]+/", routes.portfolio_path):
        raise ValueError("publishing.toml: expected a single-segment portfolio directory")
    if not re.fullmatch(r"/[a-z0-9-]+\.json", routes.manifest_path):
        raise ValueError("publishing.toml: expected a root-level JSON manifest")
    if not re.fullmatch(r"[a-z][a-z0-9_-]*", routes.exhibit_query):
        raise ValueError("publishing.toml: invalid exhibit query key")
    if not all(re.fullmatch(r"/[a-z0-9-]+/", path) for path in routes.staged_routes):
        raise ValueError("publishing.toml: expected single-segment staged directories")
    return routes


@dataclass(frozen=True)
class Entry:
    id: str
    path: str
    section: str
    file: Path
    meta: dict
    markdown: str

    @property
    def title(self):
        return self.meta["title"]

    @property
    def description(self):
        return self.meta.get("description", "")

    @property
    def date(self):
        value = self.meta.get("date")
        return date.fromisoformat(value[:10]) if isinstance(value, str) else value.date() if isinstance(value, datetime) else value

    @property
    def tags(self):
        return self.meta.get("taxonomies", {}).get("tags", [])


def slug(text):
    return re.sub(r"[^a-z0-9]+", "-", text.casefold()).strip("-")


def front_matter(file):
    source = file.read_text(encoding="utf-8")
    delimiter = "+++\n"
    if not source.startswith(delimiter) or "\n" + delimiter not in source[len(delimiter):]:
        raise ValueError(f"{file}: expected TOML front matter")
    header, body = source[len(delimiter):].split("\n" + delimiter, maxsplit=1)
    try:
        return tomllib.loads(header), body.strip()
    except tomllib.TOMLDecodeError as error:
        raise ValueError(f"{file}: {error}") from error


def read_entries(routes):
    entries = {}
    paths = set()

    def add(file, root, section, url_prefix="", id_prefix=""):
        relative = file.relative_to(root).with_suffix("")
        if relative.name == "index":
            relative = relative.parent
        stem = relative.as_posix() if relative.parts else ""
        # The same source stem is MdEntry::file in the room runtime. URL slugs are independent.
        entry_id = id_prefix + (stem or "index")
        meta, body = front_matter(file)
        segments = [slug(part) for part in relative.parts]
        if "slug" in meta:
            if not segments:
                raise ValueError(f"{file}: cannot use slug on an index page")
            segments[-1] = meta["slug"]
        default_path = "/" + "/".join(segments) + "/" if segments else "/"
        path = meta.get("path", url_prefix.rstrip("/") + default_path)
        if not re.fullmatch(r"/(?:[a-z0-9-]+/)+", path) or not re.fullmatch(r"[\w/-]+", entry_id, re.ASCII):
            raise ValueError(f"{file}: invalid ID or canonical path ({entry_id!r}, {path!r})")
        if entry_id in entries or path in paths:
            raise ValueError(f"{file}: duplicated ID or canonical path ({entry_id!r}, {path!r})")
        if not isinstance(meta.get("title"), str) or not meta["title"].strip() or not body:
            raise ValueError(f"{file}: title and text are required")
        entry = Entry(entry_id, path, section, file, meta, body)
        if section in {"blog", "research"} and not isinstance(entry.date, date):
            raise ValueError(f"{file}: publication date is required")
        entries[entry_id] = entry
        paths.add(path)

    journals = CONTENT / "journals"
    for file in sorted(journals.glob("*.md")):
        add(file, journals, "journal")
    for section in ("blog", "research"):
        for file in sorted((journals / section).rglob("*.md")):
            add(file, journals, section)
    for directory, path in (("camp", "/notebooks/"), ("exhibits", "/exhibits/")):
        root = CONTENT / directory
        for file in sorted(root.glob("*.md")):
            add(file, root, directory, path)
    for file in sorted((SOURCE / "pages").glob("*.md")):
        add(file, SOURCE / "pages", "portfolio", routes.portfolio_path, "portfolio/")
    for file in sorted((SOURCE / "projects").glob("*.md")):
        add(file, SOURCE / "projects", "projects", routes.portfolio_path + "projects/", "projects/")

    for required in ("now", "workshop", "portfolio/index", "portfolio/work", "portfolio/about", "portfolio/resume", "portfolio/contact"):
        if required not in entries:
            raise ValueError(f"missing required page: {required}")
    if entries["portfolio/index"].path != routes.portfolio_path:
        raise ValueError("portfolio index does not match publishing.toml's portfolio_path")
    stations = set()
    for entry_id, station in routes.exhibits.items():
        if entry_id not in entries or not entries[entry_id].file.is_relative_to(journals):
            raise ValueError(f"publishing.toml: missing authored exhibit journal {entry_id!r}")
        if not re.fullmatch(r"[a-z][a-z0-9-]*", station) or station in stations:
            raise ValueError(f"publishing.toml: invalid or duplicate station {station!r}")
        stations.add(station)
    for source in sorted((ROOT / "src").glob("*.cpp")):
        for entry_id in re.findall(r'\bentryByFile\s*\(\s*"([\w/-]+)"\s*\)', source.read_text(encoding="utf-8")):
            if entry_id not in entries:
                raise ValueError(f"{source}: room references missing journal {entry_id!r}")
    return entries


def manifest(routes, entries, world_published):
    return {
        "version": 1,
        "base_url": routes.base_url,
        "world_path": routes.world_path,
        "portfolio_path": routes.portfolio_path,
        "exhibit_query": routes.exhibit_query,
        "world_published": world_published,
        "entries": {
            entry_id: {
                "title": entry.title,
                "path": entry.path,
                "url": routes.base_url + entry.path,
                **({"exhibit_id": routes.exhibits[entry_id], "exhibit_url": routes.locate(entry_id)}
                   if world_published and entry_id in routes.exhibits else {}),
            }
            for entry_id, entry in sorted(entries.items())
        },
    }


def page(routes, world_published, entries, path, title, body, description="", *, published=None, tags=()):
    display_title = title if title == routes.author else f"{title} — {routes.author}"
    canonical = escape(routes.base_url + path)
    image = escape(routes.base_url + "/assets/atelier-social.jpg")
    image_alt = "The Atelier’s candlelit foyer, with gilt paintings and a stone arch opening onto the library."
    description = escape(description or "The keeper is away on expedition, but the lamps are lit. Explore Justin Woodring’s research, projects, and writing in the Atelier.")
    object_type = "article" if published else "website"
    article_metadata = ""
    if published:
        article_metadata = f'\n<meta property="article:published_time" content="{published.isoformat()}">'
        article_metadata += "".join(f'\n<meta property="article:tag" content="{escape(tag)}">' for tag in tags)
    nav = [(entries[page_id].path, label) for page_id, label in (
        ("portfolio/work", "Work"), ("portfolio/about", "About"), ("portfolio/resume", "Résumé"),
        ("portfolio/contact", "Contact"),
    )]
    nav.insert(1, ("/blog/", "Writing"))
    if world_published:
        nav.append((routes.world_path, "Enter the Atelier"))
    links = []
    for href, label in nav:
        current = ' aria-current="page"' if href == path else ""
        links.append(f'<a href="{escape(href)}"{current}>{label}</a>')
    return f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{escape(display_title)}</title>
<meta name="description" content="{description}">
<link rel="canonical" href="{canonical}">
<meta property="og:type" content="{object_type}">
<meta property="og:site_name" content="The Atelier">
<meta property="og:locale" content="en_US">
<meta property="og:url" content="{canonical}">
<meta property="og:title" content="{escape(display_title)}">
<meta property="og:description" content="{description}">
<meta property="og:image" content="{image}">
<meta property="og:image:type" content="image/jpeg">
<meta property="og:image:width" content="1200">
<meta property="og:image:height" content="630">
<meta property="og:image:alt" content="{image_alt}">
<meta name="twitter:card" content="summary_large_image">
<meta name="twitter:title" content="{escape(display_title)}">
<meta name="twitter:description" content="{description}">
<meta name="twitter:image" content="{image}">
<meta name="twitter:image:alt" content="{image_alt}">{article_metadata}
<link rel="alternate" type="application/atom+xml" title="Writing and research" href="/atom.xml">
<link rel="stylesheet" href="{escape(routes.portfolio_path)}reading.css">
</head>
<body>
<a class="skip" href="#main-content">Skip to content</a>
<header class="site-header">
<a class="site-name" href="{escape(routes.portfolio_path)}">{escape(routes.author)}</a>
<nav aria-label="Primary">{' '.join(links)}</nav>
</header>
<main id="main-content">
<h1>{escape(title)}</h1>
{body}
</main>
<footer><a href="{escape(entries['now'].path)}">Now</a> · <a href="{escape(entries['workshop'].path)}">Workshop</a> · <a href="/atom.xml">Atom feed</a> · <a href="/sitemap.xml">Sitemap</a></footer>
</body>
</html>
'''


def local_target(routes, href, origin_path):
    """Resolve links to this site; return None for external destinations."""
    url = urlsplit(urljoin(routes.base_url + origin_path, href))
    origin = urlsplit(routes.base_url)
    if url.netloc != origin.netloc or url.scheme not in {"https", "http"}:
        return None
    return unquote(url.path) or "/", unquote(url.fragment)


def render_entry(markdown, routes, entries, entry, paths):
    def rewrite(tokens):
        for token in tokens:
            attr = {"link_open": "href", "image": "src"}.get(token.type)
            if attr:
                href = token.attrGet(attr)
                if href.startswith("entry:"):
                    entry_id = unquote(href.removeprefix("entry:"))
                    if entry_id not in entries:
                        raise ValueError(f"{entry.file}: unknown entry {entry_id!r}")
                    token.attrSet(attr, entries[entry_id].path)
                else:
                    target = local_target(routes, href, entry.path)
                    if target is not None:
                        target_path, _ = target
                        url = urlsplit(href)
                        if target_path not in paths and target_path + "/" in paths:
                            target_path += "/"
                        token.attrSet(attr, urlunsplit(("", "", quote(target_path, safe="/"), url.query, url.fragment)))
            if token.children:
                rewrite(token.children)

    env = {}
    tokens = markdown.parse(entry.markdown, env)
    rewrite(tokens)
    return markdown.renderer.render(tokens, markdown.options, env)


def reading_list(entries):
    if not entries:
        raise ValueError("cannot publish an empty reading list")
    items = []
    for entry in entries:
        stamp = f' <time datetime="{entry.date.isoformat()}">{entry.date.isoformat()}</time>' if entry.date else ""
        description = f"<p>{escape(entry.description)}</p>" if entry.description else ""
        items.append(f'<li><a href="{escape(entry.path)}">{escape(entry.title)}</a>{stamp}{description}</li>')
    return '<ul class="reading-list">\n' + "\n".join(items) + "\n</ul>"


def add_xml(parent, tag, text):
    element = ET.SubElement(parent, tag)
    element.text = text
    return element


def xml_bytes(root):
    ET.indent(root)
    return ET.tostring(root, encoding="utf-8", xml_declaration=True) + b"\n"


def atom_feed(routes, entries, rendered):
    feed = ET.Element("feed", xmlns="http://www.w3.org/2005/Atom")
    add_xml(feed, "title", f"{routes.author} — Writing and research")
    add_xml(feed, "id", routes.base_url + "/atom.xml")
    ET.SubElement(feed, "link", href=routes.base_url + "/atom.xml", rel="self")
    ET.SubElement(feed, "link", href=routes.base_url + routes.portfolio_path)
    add_xml(ET.SubElement(feed, "author"), "name", routes.author)

    def iso_time(entry):
        return datetime.combine(entry.date, time(), timezone.utc).isoformat()

    add_xml(feed, "updated", iso_time(entries[0]))
    for entry in entries:
        item = ET.SubElement(feed, "entry", {"xml:base": routes.base_url + entry.path})
        add_xml(item, "id", routes.base_url + entry.path)
        add_xml(item, "title", entry.title)
        ET.SubElement(item, "link", href=routes.base_url + entry.path)
        add_xml(item, "updated", iso_time(entry))
        if entry.description:
            add_xml(item, "summary", entry.description)
        for tag in entry.tags:
            ET.SubElement(item, "category", term=tag)
        add_xml(item, "content", rendered[entry.id]).set("type", "html")
    return xml_bytes(feed)


def sitemap(routes, pages):
    listing = ET.Element("urlset", xmlns="http://www.sitemaps.org/schemas/sitemap/0.9")
    for path, stamp in sorted(pages.items()):
        item = ET.SubElement(listing, "url")
        add_xml(item, "loc", routes.base_url + path)
        if stamp:
            add_xml(item, "lastmod", stamp.isoformat())
    return xml_bytes(listing)


def build_files(routes, entries, world_published):
    """Return complete published text files (route -> UTF-8 bytes or local asset)."""
    files = {}

    def put(path, value):
        if path in files:
            raise ValueError(f"multiple public files for {path}")
        files[path] = value.encode("utf-8") if isinstance(value, str) else value

    static = SOURCE / "static"
    for file in sorted(static.rglob("*")):
        if file.is_file() and file.name != ".DS_Store":
            path = file.relative_to(static).as_posix()
            if path == "portfolio/reading.css":
                path = routes.portfolio_path.lstrip("/") + "reading.css"
            put("/" + path, file)
    for entry in entries.values():
        if entry.file.name == "index.md" and entry.file.is_relative_to(CONTENT / "journals"):
            for file in sorted(entry.file.parent.rglob("*")):
                if file.is_file() and file.suffix != ".md" and file.name != ".DS_Store":
                    put(entry.path + file.relative_to(entry.file.parent).as_posix(), file)

    recent = sorted((entry for entry in entries.values() if entry.date), key=lambda e: (e.date, e.path), reverse=True)
    writing = [entry for entry in recent if entry.section == "blog"]
    research = [entry for entry in recent if entry.section == "research"]
    tag_map = {}
    for entry in writing:
        for tag in entry.tags:
            tag_map.setdefault(tag, []).append(entry)
    index_pages = {
        "/blog/": ("Writing", reading_list(writing)),
        "/research/": ("Research", reading_list(research)),
        "/notebooks/": ("Notebooks", reading_list([entry for entry in entries.values() if entry.section == "camp"])),
        "/tags/": ("Writing by topic", "<ul>" + "".join(f'<li><a href="/tags/{slug(tag)}/">{escape(tag)}</a></li>' for tag in sorted(tag_map)) + "</ul>"),
    }
    for tag, tagged in sorted(tag_map.items()):
        path = f"/tags/{slug(tag)}/"
        if path in index_pages:
            raise ValueError(f"invalid or duplicate tag slug: {tag!r}")
        index_pages[path] = (tag, reading_list(tagged))

    catalog = manifest(routes, entries, world_published)
    pages = {entry.path: entry.date for entry in entries.values()} | dict.fromkeys(index_pages)
    if world_published:
        pages[routes.world_path] = None
    paths = pages.keys() | files.keys()
    markdown = MarkdownIt("commonmark", {"html": False}).enable(["table", "strikethrough"])
    rendered = {}
    for entry in entries.values():
        rendered[entry.id] = render_entry(markdown, routes, entries, entry, paths)
        lede = f'<p class="lede">{escape(entry.description)}</p>\n' if entry.description else ""
        date_html = f'<p class="byline"><time datetime="{entry.date.isoformat()}">{entry.date.isoformat()}</time></p>\n' if entry.date else ""
        body = f"{lede}{date_html}<article>\n{rendered[entry.id]}</article>\n"
        if entry.tags:
            body += '<p class="byline">Topics: ' + ", ".join(f'<a href="/tags/{slug(tag)}/">{escape(tag)}</a>' for tag in entry.tags) + "</p>\n"
        exhibit_url = catalog["entries"][entry.id].get("exhibit_url")
        if exhibit_url:
            body += f'<aside class="exhibit"><a data-atelier-exhibit="{escape(entry.id)}" href="{escape(exhibit_url)}">Find it in the Atelier</a></aside>\n'
        put(entry.path, page(routes, world_published, entries, entry.path, entry.title, body, entry.description,
                             published=entry.date, tags=entry.tags))
    for path, (title, body) in index_pages.items():
        put(path, page(routes, world_published, entries, path, title, body))
    put(routes.manifest_path, json.dumps(catalog, indent=2, ensure_ascii=False) + "\n")
    put("/atom.xml", atom_feed(routes, [entry for entry in recent if entry.section in {"blog", "research"}], rendered))
    put("/sitemap.xml", sitemap(routes, pages))
    put("/robots.txt", f"User-agent: *\nAllow: /\nSitemap: {routes.base_url}/sitemap.xml\n")
    return files


def output_name(path):
    return path.lstrip("/") + ("index.html" if path.endswith("/") else "")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path, help="empty output directory")
    parser.add_argument("--text-only", action="store_true", help="omit links to an unpublished 3D entrance")
    args = parser.parse_args()
    try:
        if args.output.exists() and (not args.output.is_dir() or any(args.output.iterdir())):
            raise ValueError(f"{args.output}: output directory is not empty")
        routes = routes_from_source()
        entries = read_entries(routes)
        files = build_files(routes, entries, not args.text_only)
        from check_portfolio import validate_links
        validate_links(routes, files, not args.text_only)
        file_names = set()
        for path, value in files.items():
            filename = output_name(path)
            if filename in file_names:
                raise ValueError(f"multiple routes write {filename}")
            file_names.add(filename)
            target = args.output / filename
            target.parent.mkdir(parents=True, exist_ok=True)
            if isinstance(value, Path):
                shutil.copyfile(value, target)
            else:
                target.write_bytes(value)
    except (TypeError, ValueError, OSError) as error:
        parser.exit(1, f"portfolio: {error}\n")
    print(f"Published {len(entries)} entries to {args.output}")


if __name__ == "__main__":
    main()
